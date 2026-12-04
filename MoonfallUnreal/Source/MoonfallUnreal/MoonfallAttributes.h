#pragma once
#include <limits>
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
 // Core gear remains unchanged. Additional armor contributes offense
 // without introducing new health/save accounting.
 constexpr FPrimary BuildArmorPrimary(FPrimary Core,int Head,int Shoulders,int Legs) {
  Core.Intellect+=Clamp(Head,0,25);
  Core.Strength+=Clamp(Shoulders,0,25);
  Core.Agility+=Clamp(Legs,0,25);
  return Core;
 }
 // Legendary armor adds a small slot-specific offensive rating. The live
 // combat curves retain their existing diminishing returns and ceilings.
 constexpr int LegendaryArmorPrimaryPoints(int Slot,int Tier,int Rarity) {
  return Tier>=1&&Tier<=25&&Rarity==5?(Slot==3?6:Slot==4?5:Slot==6?5:0):0;
 }
 constexpr FPrimary ApplyLegendaryArmorPrimary(FPrimary Core,int HeadTier,int HeadRarity,
    int ShoulderTier,int ShoulderRarity,int LegTier,int LegRarity) {
  Core.Intellect+=LegendaryArmorPrimaryPoints(3,HeadTier,HeadRarity);
  Core.Strength+=LegendaryArmorPrimaryPoints(4,ShoulderTier,ShoulderRarity);
  Core.Agility+=LegendaryArmorPrimaryPoints(6,LegTier,LegRarity);
  return Core;
 }
 static_assert(LegendaryArmorPrimaryPoints(3,25,5)==6&&LegendaryArmorPrimaryPoints(4,1,5)==5
    &&LegendaryArmorPrimaryPoints(6,25,5)==5&&LegendaryArmorPrimaryPoints(7,25,5)==0
    &&LegendaryArmorPrimaryPoints(3,0,5)==0&&LegendaryArmorPrimaryPoints(3,26,5)==0
    &&LegendaryArmorPrimaryPoints(3,25,4)==0);
 // Strength, Agility and Intellect affect hostile damage. Stamina tracks existing health progression.
 // Preserve the original curve through 258; additional legal armor points
 // retain half the original linear rate. Bound input to attainable gear.
 constexpr int PrimaryOffenseBps(int Rating,int CapBps) {
  const int Points=Clamp(Rating,0,283);
  const int Early=Clamp(Points,0,200);
  const int Late=Clamp(Points-200,0,58);
  return Early*(CapBps/250)+Late*(CapBps-CapBps/250*200)/58
      +Clamp(Points-258,0,25)*(CapBps/500);
 }
 constexpr int PhysicalBonusBps(int Strength) {return PrimaryOffenseBps(Strength,2000);}
 constexpr int FinesseBonusBps(int Agility) {return PrimaryOffenseBps(Agility,1000);}
 // Combine additive physical bonuses before multiplying existing damage.
 constexpr int MeleeBonusBps(FPrimary Stats) {
  return PhysicalBonusBps(Stats.Strength)+FinesseBonusBps(Stats.Agility);
 }
 constexpr int SpellBonusBps(int Intellect) {return PrimaryOffenseBps(Intellect,2000);}
 // Only earned points above the baseline contribute to existing permanent health.
 constexpr int HealthBonus(int Stamina) {return (Clamp(Stamina,10,233)-10)*2;}
 // Existing character traits, shared by actual gameplay and the stat sheet.
 // Preserve original float multiplication and bounds.
 constexpr float TraitBonus(int Points,float Rate,float Ceiling) {
  const float Raw=Points*Rate;
  return Raw<0.f?0.f:Raw>Ceiling?Ceiling:Raw;
 }
 constexpr float MightSpellBonus(int Points) {return TraitBonus(Points,0.001f,0.10f);}
 constexpr float InsightManaBonus(int Points) {return TraitBonus(Points,0.002f,0.20f);}
 constexpr float ResolveStaminaBonus(int Points) {return TraitBonus(Points,0.003f,0.30f);}
 // Core gear contributions shared by the equipped-item preview and gameplay.
 // Individual terms preserve the original addition order at each call site.
 // Keep ordinary tier progression unchanged. Elite and boss drops beyond
 // tier 20 retain half the nominal marginal spell bonus rather than going flat.
 constexpr float WeaponTierSpellBonus(int Tier) {
  return TraitBonus(Tier,0.018f,0.35f)+0.009f*Clamp(Clamp(Tier,0,25)-20,0,5);
 }
 constexpr float WeaponRaritySpellBonus(int Rarity) {return TraitBonus(Rarity,0.015f,0.075f);}
 constexpr float WeaponForceSpellBonus(bool Active) {return Active?0.06f:0.f;}
 // Tier 21 preserves the original bonus; higher tiers retain half marginal gain.
 constexpr float AccessoryTierManaBonus(int Tier) {
  return TraitBonus(Tier,0.012f,0.25f)+0.006f*Clamp(Clamp(Tier,0,25)-21,0,4);
 }
 constexpr float AccessoryRarityManaBonus(int Rarity) {return TraitBonus(Rarity,0.02f,0.10f);}
 constexpr float AccessoryFocusManaBonus(bool Active) {return Active?0.08f:0.f;}
 // Owned boots grant 0.4% ground movement speed per tier, capped at 10%.
 constexpr int SpeedBonusBps(int FeetTier) {return 40*Clamp(FeetTier,0,25);}
 // Owned bracers convert 0.2% of confirmed damage per tier into health, capped at 5%.
 constexpr int LeechBonusBps(int WristTier) {return 20*Clamp(WristTier,0,25);}
 // Tertiary ratings retain base tier progression and gain extra
 // equipment value at reduced effectiveness above their former ceilings.
 constexpr int SoftTertiaryBps(int Raw,int Threshold) {
  return Raw<=Threshold?Raw:Threshold+(Raw-Threshold)/2;
 }
 constexpr int EquippedRarityBps(int Tier,int Rarity,int PerPoint) {
  return Tier>0?Clamp(Rarity,0,5)*PerPoint:0;
 }
 // Slot-exclusive legendary effects use existing tertiary diminishing returns.
 constexpr int LegendaryTertiaryBps(int Tier,int Rarity,int Bonus) {
  return Tier>=1&&Tier<=25&&Rarity==5?Bonus:0;
 }
 constexpr int GearSpeedBps(int Tier,int Rarity) {
  return SoftTertiaryBps(SpeedBonusBps(Tier)+EquippedRarityBps(Tier,Rarity,60)
    +LegendaryTertiaryBps(Tier,Rarity,100),1000);
 }
 constexpr int GearLeechBps(int WristTier,int WristRarity,int HandTier,int HandRarity) {
  const int Raw=LeechBonusBps(WristTier)+EquippedRarityBps(WristTier,WristRarity,30)
    +10*Clamp(HandTier,0,25)+EquippedRarityBps(HandTier,HandRarity,20)
    +LegendaryTertiaryBps(WristTier,WristRarity,75)+LegendaryTertiaryBps(HandTier,HandRarity,50);
  return SoftTertiaryBps(Raw,500);
 }
 static_assert(LegendaryTertiaryBps(25,5,100)==100&&LegendaryTertiaryBps(0,5,100)==0
    &&LegendaryTertiaryBps(26,5,100)==0&&LegendaryTertiaryBps(25,4,100)==0);
 // Direct stat changes for a same-slot replacement; other gear effects are separate.
 struct FGearDelta {int Strength=0,Agility=0,Intellect=0,Stamina=0,SpeedBps=0,LeechBps=0;};
 constexpr FGearDelta GearDelta(int Slot,int Before,int After) {
  const int D=Clamp(After,0,25)-Clamp(Before,0,25);
  return Slot==0?FGearDelta{2*D,D,0,0,0,0}
    :Slot==1?FGearDelta{0,D,0,D,0,0}
    :Slot==2?FGearDelta{0,0,2*D,0,0,0}
    :Slot==3?FGearDelta{0,0,D,0,0,0}
    :Slot==4?FGearDelta{D,0,0,0,0,0}
    :Slot==6?FGearDelta{0,D,0,0,0,0}
    :Slot==7?FGearDelta{0,0,0,0,SpeedBonusBps(After)-SpeedBonusBps(Before),0}
    :Slot==11?FGearDelta{0,0,0,0,0,LeechBonusBps(After)-LeechBonusBps(Before)}
    :FGearDelta{};
 }
 // All earned and restored levels use one spell progression rule.
 // Retain the original float operation order and legal level curve.
 constexpr float LevelSpellPowerMultiplier(int Level) {
  const int Earned=Clamp(Level,1,100)-1;
  return 1.f+0.025f*Clamp(Earned,0,30)+0.012f*Clamp(Earned-30,0,69);
 }
 // Melee gains more dependable level progression without matching
 // mana-limited spell burst scaling. Keep the gentler slope after level 31.
 constexpr int MeleeLevelBonusBps(int Level) {
  const int Earned=Clamp(Level,1,100)-1;
  return 100*Clamp(Earned,0,30)+70*Clamp(Earned-30,0,69);
 }
 // Read-only build guidance. A tie deliberately leaves the next family open.
 struct FSetBuildProfile {int ActiveFamilies=0,CompleteFamilies=0,NextTrait=0,PiecesNeeded=0;};
 constexpr FSetBuildProfile SetBuildProfile(int Force,int Ward,int Focus) {
  FSetBuildProfile Out{};
  const int Counts[]={Force,Ward,Focus};
  for(int I=0;I<3;++I){
   const int N=Clamp(Counts[I],0,24);
   if(N>=2)++Out.ActiveFamilies;
   if(N>=4){++Out.CompleteFamilies;continue;}
   if(N==0)continue;
   // One more piece reaches the next existing 2/3/4 threshold.
   if(Out.PiecesNeeded==0){Out.NextTrait=I+1;Out.PiecesNeeded=1;}
   else Out.NextTrait=0;
  }
  return Out;
 }
 // Shared raw set rules: Force (crit/mastery), Ward (versatility/armor),
 // Focus (haste/mana regeneration). Use the exact original float values.
 constexpr float TwoPieceSetBonus(int Trait,int Pieces) {
  return Pieces<2?0.f:Trait==1?0.03f:Trait==2?0.03f:Trait==3?0.04f:0.f;
 }
 constexpr float ThreePieceSetBonus(int Trait,int Pieces) {
  return Pieces<3?0.f:Trait==1?0.04f:Trait==2?0.025f:Trait==3?0.06f:0.f;
 }
 // Four-piece specialization extends existing two/three-piece bonuses.
 // Force: mastery, Ward: versatility, Focus: haste. All are raw ratings.
 constexpr int FourPieceSetBps(int Trait,int Pieces) {
  return Pieces<4?0:Trait==1?200:Trait==2?150:Trait==3?200:0;
 }
 // Non-core, non-ring gear contributes small raw secondary ratings.
 // First 20 rarity points grant 10 bps each, later legal points grant 5.
 constexpr int ExtraAffixBps(int RaritySum) {return 10*Clamp(RaritySum,0,20)+5*Clamp(Clamp(RaritySum,0,55)-20,0,35);}
 // Legendary non-core gear grants an extra raw 0.5% per trait piece,
 // First three grant 50 bps each; later pieces grant 25 before shared DR.
 constexpr int LegendaryAffixBps(int Pieces) {return 50*Clamp(Pieces,0,3)+25*Clamp(Clamp(Pieces,0,11)-3,0,8);}
 // Matching legendary non-core, non-ring pieces grant a bounded synergy.
 // Two pieces unlock the first bonus; four unlock the final tier.
 constexpr int LegendarySetSynergyBps(int Trait,int Pieces) {
  return Trait<1||Trait>3||Pieces<2?0:Trait==2?(Pieces>=4?75:35):(Pieces>=4?100:50);
 }
 static_assert(LegendarySetSynergyBps(1,1)==0&&LegendarySetSynergyBps(1,2)==50
    &&LegendarySetSynergyBps(1,4)==100&&LegendarySetSynergyBps(2,2)==35
    &&LegendarySetSynergyBps(2,4)==75&&LegendarySetSynergyBps(3,99)==100
    &&LegendarySetSynergyBps(0,4)==0&&LegendarySetSynergyBps(4,4)==0);
 // Legendary gloves can restore stamina on a confirmed primary critical hit.
 // The cooldown is shared across targets and cannot be reset by equipping gear.
 constexpr float LegendaryCriticalStamina(float Now,float Last,float Damage,float Current,float Maximum,bool Equipped,bool Critical,bool Eligible) {
  constexpr float Limit=std::numeric_limits<float>::max();
  if(!Equipped||!Critical||!Eligible||!(Now>=0.f&&Now<=Limit)||!(Last>=-1.f&&Last<=Now)
      ||!(Damage>0.f&&Damage<=Limit)||!(Current>=0.f&&Maximum>Current&&Maximum<=Limit)
      ||(Last>=0.f&&Now-Last<6.f))return 0.f;
  const float Missing=Maximum-Current;
  return Missing<4.f?Missing:4.f;
 }
 static_assert(LegendaryCriticalStamina(0,-1,20,50,100,true,true,true)==4.f
    &&LegendaryCriticalStamina(5,0,20,50,100,true,true,true)==0.f
    &&LegendaryCriticalStamina(6,0,20,98,100,true,true,true)==2.f
    &&LegendaryCriticalStamina(6,0,0,50,100,true,true,true)==0.f
    &&LegendaryCriticalStamina(6,0,20,50,100,true,false,true)==0.f
    &&LegendaryCriticalStamina(6,0,20,50,100,true,true,false)==0.f
    &&LegendaryCriticalStamina(2,3,20,50,100,true,true,true)==0.f);
 // A legendary weapon rewards confirmed combo milestones with posture
 // pressure, not a second damage hit. Bosses receive a smaller bonus.
 constexpr float LegendaryComboPosture(float Now,float Last,int Stage,bool Equipped,bool Eligible,bool Boss) {
  if(!Equipped||!Eligible||!(Now>=0.f&&Now<=std::numeric_limits<float>::max())
     ||!(Last>=-1.f&&Last<=Now)||(Last>=0.f&&Now-Last<8.f)
     ||(Stage!=4&&Stage!=8&&Stage!=12))return 0.f;
  return Boss?3.f:6.f;
 }
 static_assert(LegendaryComboPosture(0,-1,4,true,true,false)==6.f
    &&LegendaryComboPosture(8,0,8,true,true,true)==3.f
    &&LegendaryComboPosture(7,0,12,true,true,false)==0.f
    &&LegendaryComboPosture(8,0,5,true,true,false)==0.f
    &&LegendaryComboPosture(8,0,4,false,true,false)==0.f
    &&LegendaryComboPosture(8,0,4,true,false,false)==0.f
    &&LegendaryComboPosture(2,3,4,true,true,false)==0.f);
 // A legendary helmet recovers a fraction of paid mana on a confirmed
 // elemental reaction. Never reimburse more than 20% of the cast cost.
 constexpr float LegendaryElementMana(float Now,float Last,float Damage,float Paid,float Current,float Maximum,bool Equipped,bool Reaction) {
  constexpr float Limit=std::numeric_limits<float>::max();
  if(!Equipped||!Reaction||!(Now>=0.f&&Now<=Limit)||!(Last>=-1.f&&Last<=Now)
      ||(Last>=0.f&&Now-Last<10.f)||!(Damage>0.f&&Damage<=Limit)
      ||!(Paid>0.f&&Paid<=Limit)||!(Current>=0.f&&Maximum>Current&&Maximum<=Limit))return 0.f;
  const float Budget=Paid*0.2f<5.f?Paid*0.2f:5.f;
  const float Missing=Maximum-Current;
  return Missing<Budget?Missing:Budget;
 }
 static_assert(LegendaryElementMana(0,-1,20,20,50,100,true,true)==4.f
    &&LegendaryElementMana(9,0,20,25,50,100,true,true)==0.f
    &&LegendaryElementMana(10,0,20,25,99,100,true,true)==1.f
    &&LegendaryElementMana(10,0,20,50,50,100,true,true)==5.f
    &&LegendaryElementMana(10,0,0,20,50,100,true,true)==0.f
    &&LegendaryElementMana(10,0,20,20,50,100,true,false)==0.f
    &&LegendaryElementMana(10,0,20,20,50,100,false,true)==0.f);
 // Haste accelerates melee recovery using the same rate convention as spells.
 inline constexpr float MaxCombatHaste=1.f;
 constexpr float UnitRating(float Value) {return !(Value>0.f)?0.f:Value>1.f?1.f:Value;}
 constexpr float MeleeHasteRate(float Haste) {return 1.f+UnitRating(Haste); }
 // Critical strike has the same base and legendary multipliers for both attack families.
 constexpr float CriticalMultiplier(bool Critical,bool Legendary) {
  return Critical?(Legendary?1.65f:1.5f):1.f;
 }
 // Existing equipment-only mitigation ceiling. Shared by gameplay and HUD.
 inline constexpr float EquipmentArmorCeiling=0.34f;
 // Legendary perk values are shared by gameplay and character-sheet labels.
 constexpr float LegendaryArmorBonus(bool Active) {return Active?0.015f:0.f;}
 constexpr float LegendaryHasteBonus(bool Active) {return Active?0.025f:0.f;}

 // One armor policy for the live character, stat sheet and engine-free tests.
 // The original 34% equipment cap is shared by shields and armor.
 constexpr float EquipmentMitigation(int Tier,bool Ward,int Rarity,float Versatility,int WardPieces,bool Legendary,float Shield) {
  const float SafeVersatility=Versatility>=0.f&&Versatility<=std::numeric_limits<float>::max()?Versatility:0.f;
  const float SafeShield=Shield>=0.f&&Shield<=0.065f?Shield:0.f;
  const float Raw=Clamp(Tier,0,25)*0.01f+(Ward?0.06f:0.f)
      +Clamp(Rarity,0,5)*0.005f+SafeVersatility*0.5f
      +ThreePieceSetBonus(2,WardPieces)+LegendaryArmorBonus(Legendary)+SafeShield;
  return Raw>EquipmentArmorCeiling?EquipmentArmorCeiling:Raw;
 }

 // Keep the first 80 equipped tier points unchanged; later equipment still
 // contributes to mastery at a slower rate, including all 24 slots (600 tier points).
 constexpr float GearMasteryRating(int TotalTier) {
  const int Early=Clamp(TotalTier,0,80), Late=Clamp(Clamp(TotalTier,0,250)-80,0,170);
  return Early*0.0015f+Late*(0.02f/170.f)+Clamp(Clamp(TotalTier,0,350)-250,0,100)*0.00006f
      +Clamp(Clamp(TotalTier,0,600)-350,0,250)*0.00003f;
 }
 // Preserve ordinary hits up to 250; higher damage retains half its
 // marginal value until the absolute 400-point pre-posture safety cap.
 constexpr float MeleeHitDamage(float Raw) {
  if (!(Raw>0.f)) return 0.f;
  return Raw<1.f?1.f:Raw<=250.f?Raw:Raw>=550.f?400.f:250.f+(Raw-250.f)*0.5f;
 }
 // Bound hostile spell bursts without penalizing a dual cast twice.
 // Thresholds scale with the existing validated cast multiplier; healing is separate.
 constexpr float SpellHitDamage(float Raw,float CastMultiplier) {
  if (!(Raw>0.f) || !(CastMultiplier>0.f) || CastMultiplier>2.f) return 0.f;
  const float Soft=400.f*CastMultiplier, Hard=650.f*CastMultiplier;
  if(Raw<=Soft)return Raw;
  const float Effective=Soft+(Raw-Soft)*0.5f;
  return Effective<Hard?Effective:Hard;
 }
 // Preserve elite/boss vitality and levels 1–31. Slow ordinary enemy HP
 // growth after level 31 to improve routine encounter pacing without reducing incoming damage.
 constexpr int EnemyHealthScaleBps(int Level,bool bEliteOrBoss) {
  const int Earned=Clamp(Level,1,100)-1;
  return 10000+(bEliteOrBoss?350:250)*Clamp(Earned,0,30)
      +(bEliteOrBoss?180:50)*Clamp(Earned-30,0,69);
 }
 constexpr int EnemyDamageScaleBps(int Level) {
  const int Earned=Clamp(Level,1,100)-1;
  return 10000+120*Clamp(Earned,0,30)+60*Clamp(Earned-30,0,69);
 }
 // WoW-inspired diminishing returns, tuned to Moonfall's existing stat limits.
 // The innate baseline is exempt; bonuses above 60%, 80%, and 100% of
 // reference headroom earn 90%, 80%, and 70% of their previous linear value.
 constexpr float SecondaryRating(float Raw,float Base,float Reference) {
  const float Span=Reference-Base;
  if (!(Span>0.f) || !(Raw>Base) || !(Raw<=std::numeric_limits<float>::max())) return Base;
  const float Bonus=Raw-Base;
  const float First=Span*0.6f, Second=Span*0.8f;
  const float Value=Bonus<=First?Bonus:
    Bonus<=Second?First+(Bonus-First)*0.9f:
    Bonus<=Span?First+(Second-First)*0.9f+(Bonus-Second)*0.8f:
    First+(Second-First)*0.9f+(Span-Second)*0.8f+(Bonus-Span)*0.7f;
  return Base+Value;
 }
 // Reference is a soft scaling anchor, not a ceiling.
 constexpr bool SecondaryInDiminishingReturns(float Effective,float Base,float Reference) {
  return Reference>Base&&Effective>Base+(Reference-Base)*0.6f;
 }
 // Preserve early equipment progression. Endgame elites and bosses can
 // drop higher tiers, while ordinary loot and vendor tiers stay unchanged.
 constexpr int LootTier(int Level,bool Elite,bool Boss) {
  if(Level<1||Level>100)return 0;
  const int Premium=Boss?2+Clamp(Level-55,0,45)/15:
      Elite?1+Clamp(Level-60,0,40)/20:0;
  return Clamp(Level/5+Premium,1,25);
 }
 // Boss-only premium among encounter drops, without changing rarity odds.
 constexpr int EncounterLootTier(int Level,bool Elite,bool Boss,int Rarity) {
  const int Base=LootTier(Level,Elite,Boss);
  if(!Boss||Rarity!=5||Level<90||Level>100)return Base;
  return Clamp(Base,Level>=95?25:24,25);
 }
 // Endgame rewards grow in small steps after level 60.
 constexpr int EndgameLootStep(int Level) {return Clamp(Clamp(Level,1,100)-60,0,40)/10;}
 constexpr int BossLegendaryChance(int Level) {return 12+EndgameLootStep(Level);}
 constexpr int BossEpicOrBetterChance(int Level) {return 40+2*EndgameLootStep(Level);}
 constexpr int EliteLegendaryChance(int Level) {return 3+EndgameLootStep(Level)/2;}
 constexpr int EliteEpicOrBetterChance(int Level) {return 12+EndgameLootStep(Level);}
 // One deterministic percentile roll; Luck cannot bypass rarity level gates.
 constexpr int LootRarity(int Level,bool Elite,bool Boss,int Roll,int LuckBps) {
  const int L=Clamp(Level,1,100), R=Clamp(Roll,0,99);
  const int Luck=Clamp(LuckBps,0,500)/100;
  const int Bias=Clamp(L/5,0,12)+Luck;
  if(Boss) return L>=60&&R<BossLegendaryChance(L)+Luck?5:L>=30&&R<BossEpicOrBetterChance(L)+Luck?4:3;
  if(Elite) return L>=50&&R<EliteLegendaryChance(L)+Luck/2?5:L>=20&&R<EliteEpicOrBetterChance(L)+Luck?4:R<27+Luck?3:2;
  return L>=60&&R<1+Luck/3?5:L>=40&&R<3+Luck/2?4:
      R<3+Bias/3?3:R<18+Bias?2:R<53+Bias?1:0;
 }
 // Basis-point roll preserves zero and maximum Luck distributions.
 constexpr int LootRarityPrecise(int Level,bool Elite,bool Boss,int Roll,int LuckBps) {
  const int L=Clamp(Level,1,100), R=Clamp(Roll,0,9999);
  const int Luck=Clamp(LuckBps,0,800), Bias=Clamp(L/5,0,12);
  if(Boss)return L>=60&&R<100*BossLegendaryChance(L)+Luck?5:L>=30&&R<100*BossEpicOrBetterChance(L)+Luck?4:3;
  if(Elite)return L>=50&&R<100*EliteLegendaryChance(L)+Luck*2/5?5:L>=20&&R<100*EliteEpicOrBetterChance(L)+Luck?4:R<2700+Luck?3:2;
  const int Rare=100*(3+Bias/3)+Luck*((Bias+5)/3-Bias/3)/5;
  return L>=60&&R<100+Luck/5?5:L>=40&&R<300+Luck*2/5?4:
      R<Rare?3:R<100*(18+Bias)+Luck?2:R<100*(53+Bias)+Luck?1:0;
 }
 constexpr int LevelHealthGain(int Levels) {return 4*Clamp(Levels,0,99);}
 constexpr int ArmorHealthDelta(int Before,int After) {return 2*(Clamp(After,0,25)-Clamp(Before,0,25));}
}
