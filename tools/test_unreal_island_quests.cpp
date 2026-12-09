#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallSkillMastery.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallPackTactics.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallBossPhasePolicy.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallIslandQuest.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallAquaticRewards.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallAquaticTactics.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallOceanEvents.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallOceanGathering.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallOceanCrafting.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallFishing.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallLegendaryFishingGuide.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallMoney.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallProfessionLedger.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallRegionalFishing.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallRegionalDiscovery.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallRegionalAtlas.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallRegionalResourceForecast.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallProfessionUI.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallProfessionProgress.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallAttributes.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallSpellBook.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallRuneSockets.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallGearAdvisorPolicy.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallQuestXP.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallOmniattack.h"
#include <algorithm>
#include <limits>
#include <cassert>
#include <cmath>
#include <cstdio>

// Engine-free neutral encounter model, not a native playtest.
// All swings connect and use one complete four-angle cycle. No talents,
// crits, posture, guard, racial buffs, positioning or regeneration delays.
// Base HP fixtures are illustrative (normal/elite/boss), not authored encounters.
// Resource numbers are gross demand, not sustainable throughput.
struct FBalanceCycle {
    double Primary=0, Pack=0, Seconds=0, Stamina=0;
};
static FBalanceCycle NeutralMeleeCycle(int Level,int Tier,int Style) {
    using namespace MoonfallAttributes;
    using namespace MoonfallOmniattack;
    FBalanceCycle Out{};
    const auto Stats=BuildPrimary(Level,Tier,Tier,Tier);
    const float Base=(18.f+Tier*1.15f)
        *(1.f+MeleeBonusBps(Stats)*0.0001f)
        *(1.f+MeleeLevelBonusBps(Level)*0.0001f);
    for(int Angle=0;Angle<4;++Angle){
        const auto Attack=StyledProfile(Angle,Style);
        const float Raw=Base*Attack.DamageScale;
        const float Hit=MeleeHitDamage(Raw);
        Out.Primary+=Hit;
        Out.Pack+=Hit;
        for(int I=0;I<CleaveTargetCap(Angle);++I)
            Out.Pack+=MeleeHitDamage(Raw*WeaponStyle(Style).Cleave*CleaveDamageScale(Angle,I));
        const float Recovery=0.48f*Attack.RecoveryScale;
        Out.Seconds+=Recovery<0.1f?0.1f:Recovery>1.5f?1.5f:Recovery;
        Out.Stamina+=8.f;
    }
    return Out;
}
static void TestCombatBalanceMatrix(){
    using namespace MoonfallAttributes;
    using namespace MoonfallOmniattack;
    unsigned Cases=0;
    const float FixtureHP[]={80.f,160.f,400.f};
    const float ManaCosts[]={16.f,13.f,22.f,25.f,18.f,14.f};
    const float Cooldowns[]={0.8f,0.65f,1.2f,2.f,1.f,0.9f};
    for(int L=1;L<=100;++L){
        const int NormalTier=LootTier(L,false,false),EliteTier=LootTier(L,true,false),BossTier=LootTier(L,false,true);
        const int Tiers[]={NormalTier,EliteTier,BossTier};
        for(int Tier:Tiers){
            const auto Sword=NeutralMeleeCycle(L,Tier,0);
            for(int Style=0;Style<WeaponStyleCount;++Style){
                const auto Cycle=NeutralMeleeCycle(L,Tier,Style);
                const double DPS=Cycle.Primary/Cycle.Seconds;
                const double PackDPS=Cycle.Pack/Cycle.Seconds;
                const double Relative=DPS/(Sword.Primary/Sword.Seconds);
                assert(std::isfinite(DPS)&&DPS>0);
                // Dedicated melee retains its original budget. Casting-focused
                // weapons deliberately sacrifice some fallback damage for their identity.
                assert(Relative>=(Style<4?0.90:0.75)&&Relative<=1.20);
                if(Style==4||Style==5||Style==7)assert(Relative<1.0);
                if(Style==6)assert(Relative>=0.90);
                assert(PackDPS>=DPS&&PackDPS<=2.25*DPS);
                assert(Cycle.Stamina==32.0&&Cycle.Seconds>0);
                assert(std::isfinite(Cycle.Stamina/Cycle.Seconds));
                for(int Rank=0;Rank<3;++Rank){
                    const double HP=FixtureHP[Rank]*EnemyHealthScaleBps(L,Rank!=0)*0.0001;
                    const double TTK=HP/DPS;
                    assert(std::isfinite(TTK)&&TTK>0);
                    if(Rank>0)assert(TTK>FixtureHP[0]*EnemyHealthScaleBps(L,false)*0.0001/DPS);
                    ++Cases;
                }
            }
            const auto Stats=BuildPrimary(L,Tier,Tier,Tier);
            for(int School=0;School<6;++School){
                if(School==3)continue; // healing is not hostile DPS
                const float Raw=(18.f+School*5.f)*LevelSpellPowerMultiplier(L)
                    *(1.f+WeaponTierSpellBonus(Tier))
                    *(1.f+SpellBonusBps(Stats.Intellect)*0.0001f);
                const double DPS=SpellHitDamage(Raw,1.f)/Cooldowns[School];
                const double ManaDemand=ManaCosts[School]/Cooldowns[School];
                const double CombatRegen=8.f*0.5f*(1.f+AccessoryTierManaBonus(Tier));
                assert(std::isfinite(DPS)&&DPS>0);
                assert(ManaDemand>CombatRegen); // neutral repeated casting is mana-limited
                assert(SpellHitDamage(Raw*2.f,2.f)==2.f*SpellHitDamage(Raw,1.f));
                for(int Rank=0;Rank<3;++Rank){
                    const double HP=FixtureHP[Rank]*EnemyHealthScaleBps(L,Rank!=0)*0.0001;
                    assert(std::isfinite(HP/DPS)&&HP/DPS>0);
                    ++Cases;
                }
            }
        }
    }
    assert(Cases==11700);
    std::printf("Neutral combat balance matrix: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Deterministic expected-value model for neutral repeated attacks. Critical
// damage is bounded BEFORE averaging; haste uses the existing recovery policy.
// Regeneration is estimated over a repeated four-angle cycle, not tick replay.
static void TestCombatResourcePressure(){
    using namespace MoonfallAttributes;
    using namespace MoonfallOmniattack;
    struct FProfile{float RawCrit,RawHaste;bool Legendary;};
    const FProfile ProfilesToTest[]={{0.05f,0.f,false},{0.15f,0.10f,false},{0.30f,0.30f,true}};
    const float Costs[]={16.f,13.f,22.f,25.f,18.f,14.f};
    const float Cooldowns[]={0.8f,0.65f,1.2f,2.f,1.f,0.9f};
    unsigned Cases=0;
    for(int L=1;L<=100;++L){
        const int Tiers[]={LootTier(L,false,false),LootTier(L,true,false),LootTier(L,false,true)};
        for(int Tier:Tiers){
            const auto Stats=BuildPrimary(L,Tier,Tier,Tier);
            const float MeleeBase=(18.f+Tier*1.15f)*(1.f+MeleeBonusBps(Stats)*0.0001f)
                *(1.f+MeleeLevelBonusBps(L)*0.0001f);
            for(int Style=0;Style<WeaponStyleCount;++Style){
                double PreviousDPS=0,PreviousPressure=0;
                for(const auto& P:ProfilesToTest){
                    const float Crit=UnitRating(SecondaryRating(P.RawCrit,0.05f,0.25f));
                    const float Haste=UnitRating(SecondaryRating(P.RawHaste,0.f,0.20f));
                    double Damage=0,Seconds=0,Regen=0;
                    for(int Angle=0;Angle<4;++Angle){
                        const auto Attack=StyledProfile(Angle,Style);
                        const float Raw=MeleeBase*Attack.DamageScale;
                        const float Hit=MeleeHitDamage(Raw);
                        const float Critical=MeleeHitDamage(Raw*CriticalMultiplier(true,P.Legendary));
                        Damage+=(1.0-Crit)*Hit+Crit*Critical;
                        const float Recovery=0.48f*Attack.RecoveryScale/MeleeHasteRate(Haste);
                        const float Interval=Recovery<0.1f?0.1f:Recovery>1.5f?1.5f:Recovery;
                        Seconds+=Interval;
                        // Default regeneration only resumes 0.35 seconds after each swing.
                        Regen+=24.f*(Interval>0.35f?Interval-0.35f:0.f);
                    }
                    const double DPS=Damage/Seconds;
                    const double NetStamina=(32.0-Regen)/Seconds;
                    assert(std::isfinite(DPS)&&DPS>PreviousDPS);
                    assert(NetStamina>PreviousPressure&&NetStamina<=32.0/Seconds);
                    // Continuous approximation of time until a full 100-point pool is depleted.
                    assert(std::isfinite(100.0/NetStamina)&&100.0/NetStamina>0);
                    PreviousDPS=DPS;PreviousPressure=NetStamina;
                    ++Cases;
                }
            }
            for(int School=0;School<6;++School){
                if(School==3)continue;
                double PreviousDPS=0,PreviousPressure=0;
                const float Raw=(18.f+School*5.f)*LevelSpellPowerMultiplier(L)
                    *(1.f+WeaponTierSpellBonus(Tier))*(1.f+SpellBonusBps(Stats.Intellect)*0.0001f);
                const double ManaRegen=8.f*0.5f*(1.f+AccessoryTierManaBonus(Tier));
                for(const auto& P:ProfilesToTest){
                    const float Crit=UnitRating(SecondaryRating(P.RawCrit,0.05f,0.25f));
                    const float Haste=UnitRating(SecondaryRating(P.RawHaste,0.f,0.20f));
                    float Interval=0.f;
                    assert(MoonfallSpellBook::TryCooldownRemaining(Cooldowns[School],0.f,0.f,Haste,Interval));
                    assert(Interval>0.f);
                    const double Hit=(1.0-Crit)*SpellHitDamage(Raw,1.f)
                        +Crit*SpellHitDamage(Raw*CriticalMultiplier(true,P.Legendary),1.f);
                    const double Burst=Hit/Interval;
                    const double NetMana=Costs[School]/Interval-ManaRegen;
                    // Mana-only sustained ceiling during continuous combat; not a cast scheduler.
                    const double Sustained=Hit*ManaRegen/Costs[School];
                    assert(Burst>PreviousDPS&&NetMana>PreviousPressure);
                    assert(std::isfinite(Sustained)&&Sustained>0&&Sustained<Burst);
                    assert(std::isfinite(100.0/NetMana)&&100.0/NetMana>0);
                    PreviousDPS=Burst;PreviousPressure=NetMana;
                    ++Cases;
                }
            }
        }
    }
    assert(Cases==11700);
    std::printf("Critical/haste/resource pressure matrix: %u scenario checks passed.\n",Cases);
}
// Neutral pack model: one primary contact plus distinct eligible secondary
// contacts. This checks the authored cleave policy, not collision or targeting.
static void TestCombatPackScaling(){
    using namespace MoonfallAttributes;
    using namespace MoonfallOmniattack;
    unsigned Cases=0;
    for(int L=1;L<=100;++L){
        const int Tiers[]={LootTier(L,false,false),LootTier(L,true,false),LootTier(L,false,true)};
        for(int Tier:Tiers){
            const auto Stats=BuildPrimary(L,Tier,Tier,Tier);
            const float Base=(18.f+Tier*1.15f)*(1.f+MeleeBonusBps(Stats)*0.0001f)
                *(1.f+MeleeLevelBonusBps(L)*0.0001f);
            for(int Style=0;Style<WeaponStyleCount;++Style){
                const auto Reference=NeutralMeleeCycle(L,Tier,Style);
                for(int Finisher=0;Finisher<2;++Finisher){
                    double Previous=0;
                    for(int Targets=1;Targets<=8;++Targets){
                        double Primary=0,Pack=0;
                        for(int Angle=0;Angle<4;++Angle){
                            const float Raw=Base*StyledProfile(Angle,Style).DamageScale;
                            const float Hit=MeleeHitDamage(Raw);
                            Primary+=Hit;Pack+=Hit;
                            const int Cap=CleaveTargetCap(Angle);
                            const int Count=Targets-1<Cap?Targets-1:Cap;
                            assert(Count>=0&&Count<=CleaveSlots);
                            for(int Slot=0;Slot<Count;++Slot){
                                const float Secondary=MeleeHitDamage(Raw*WeaponStyle(Style).Cleave
                                    *CleaveDamageScale(Angle,Slot)*CleaveFinisherScale(Finisher!=0));
                                assert(std::isfinite(Secondary)&&Secondary>0&&Secondary<=Hit);
                                Pack+=Secondary;
                            }
                        }
                        assert(std::isfinite(Pack)&&Pack>=Primary&&Primary>0);
                        assert(Pack>=Previous);
                        assert(Pack<=Primary*2.5);
                        if(Targets==1)assert(Pack==Primary);
                        if(Targets>=5&&Finisher==0)assert(std::abs(Pack-Reference.Pack)<0.001);
                        if(Targets>5)assert(Pack==Previous);
                        const double DamagePerStamina=Pack/Reference.Stamina;
                        assert(std::isfinite(DamagePerStamina)&&DamagePerStamina>0);
                        Previous=Pack;
                        ++Cases;
                    }
                }
            }
        }
    }
    assert(Cases==38400);
    std::printf("Neutral cleave pack matrix: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Illustrative 60-second neutral action scheduler, not an engine replay.
// One action per 100ms scheduling slot; spells take priority when affordable,
// otherwise melee uses its own recovery. No AoE spells, incoming damage,
// movement, global animation lock, talent/race buffs, or crits are assumed.
static void TestMixedCombatEndurance(){
    using namespace MoonfallAttributes;
    using namespace MoonfallOmniattack;
    unsigned Cases=0;
    constexpr int Steps=600;
    constexpr double Dt=0.1, Capacity=100.0, SwingCost=8.0, StaminaRate=24.0;
    for(int L=1;L<=100;++L){
        const int Tiers[]={LootTier(L,false,false),LootTier(L,true,false),LootTier(L,false,true)};
        for(int Tier:Tiers){
            const auto Stats=BuildPrimary(L,Tier,Tier,Tier);
            const float Base=(18.f+Tier*1.15f)*(1.f+MeleeBonusBps(Stats)*0.0001f)
                *(1.f+MeleeLevelBonusBps(L)*0.0001f);
            const double ManaRate=4.0*(1.f+AccessoryTierManaBonus(Tier));
            for(int School=0;School<MoonfallSpellBook::SpellCount;++School){
                const auto& Spell=MoonfallSpellBook::Spells[School];
                if(Spell.bHealing)continue;
                const float Raw=(18.f+School*5.f)*LevelSpellPowerMultiplier(L)
                    *(1.f+WeaponTierSpellBonus(Tier))*(1.f+SpellBonusBps(Stats.Intellect)*0.0001f);
                for(int Style=0;Style<WeaponStyleCount;++Style){
                    for(int CastMultiplier=1;CastMultiplier<=2;++CastMultiplier){
                        const double SpellCost=Spell.ManaCost*CastMultiplier;
                        const double SpellDamage=SpellHitDamage(Raw*CastMultiplier,float(CastMultiplier));
                        assert(std::abs(SpellDamage-SpellHitDamage(Raw,1.f)*CastMultiplier)<0.001);
                        const int SpellTicks=int(std::ceil(Spell.Cooldown/Dt-0.000001));
                        int NextSpell=0,NextSwing=0,LastSwing=-100,Angle=0;
                        int Spells=0,Swings=0,Idle=0;
                        double Mana=Capacity,Stamina=Capacity,Damage=0,ManaGained=0,StaminaGained=0;
                        for(int T=0;T<Steps;++T){
                            if(T>0){
                                const double Room=Capacity-Mana;
                                const double Gain=Room<ManaRate*Dt?Room:ManaRate*Dt;
                                Mana+=Gain;ManaGained+=Gain;
                                // 0.35s delay: integrate just the eligible part
                                // of the previous interval, rather than a full tick.
                                const double Age=(T-LastSwing)*Dt;
                                const double Eligible=Age<=0.35?0.0:Age>=0.35+Dt?Dt:Age-0.35;
                                const double SRoom=Capacity-Stamina;
                                const double SGain=SRoom<StaminaRate*Eligible?SRoom:StaminaRate*Eligible;
                                Stamina+=SGain;StaminaGained+=SGain;
                            }
                            if(T>=NextSpell&&Mana>=SpellCost){
                                Mana-=SpellCost;Damage+=SpellDamage;
                                NextSpell=T+SpellTicks;++Spells;
                            }else if(T>=NextSwing&&Stamina>=SwingCost){
                                const auto Attack=StyledProfile(Angle,Style);
                                Damage+=MeleeHitDamage(Base*Attack.DamageScale);
                                const float RawRecovery=0.48f*Attack.RecoveryScale;
                                const double Recovery=RawRecovery<0.1f?0.1:RawRecovery>1.5f?1.5:RawRecovery;
                                NextSwing=T+int(std::ceil(Recovery/Dt-0.000001));
                                LastSwing=T;Stamina-=SwingCost;
                                Angle=(Angle+1)%4;++Swings;
                            }else ++Idle;
                            assert(Mana>=0&&Mana<=Capacity+0.000001);
                            assert(Stamina>=0&&Stamina<=Capacity+0.000001);
                        }
                        assert(Spells>0&&Swings>0&&Idle>0&&Spells+Swings+Idle==Steps);
                        assert(std::isfinite(Damage)&&Damage>0);
                        assert(std::abs(Capacity+ManaGained-Spells*SpellCost-Mana)<0.000001);
                        assert(std::abs(Capacity+StaminaGained-Swings*SwingCost-Stamina)<0.000001);
                        assert(Spells*SpellCost<=Capacity+ManaRate*(Steps-1)*Dt+0.000001);
                        assert(Swings*SwingCost<=Capacity+StaminaRate*(Steps-1)*Dt+0.000001);
                        ++Cases;
                    }
                }
            }
        }
    }
    assert(Cases==24000);
    std::printf("Mixed melee/spell endurance matrix: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Passive equipment-only survivability: no guard, dodge, parry, healing,
// race powers, damage immunity or enemy AI. Rank HP/damage are fixtures.
static void TestDefensiveEndurance(){
    using namespace MoonfallAttributes;
    using namespace MoonfallOmniattack;
    struct FDefense {bool Ward;int Rarity;float Versatility;int Pieces;bool Legendary;};
    const FDefense Builds[]={{false,0,0.f,0,false},{true,3,0.06f,3,false},{true,5,0.14f,4,true}};
    const double HealthFixtures[]={80.0,160.0,400.0};
    const double DamageFixtures[]={8.0,16.0,32.0};
    unsigned Cases=0;
    static_assert(EquipmentMitigation(0,false,0,0.f,0,false,0.f)==0.f);
    static_assert(EquipmentMitigation(25,true,5,1.f,4,true,0.065f)==EquipmentArmorCeiling);
    assert(EquipmentMitigation(-1,false,-1,-1.f,0,false,-1.f)==0.f);
    assert(EquipmentMitigation(0,false,0,std::numeric_limits<float>::quiet_NaN(),0,false,
        std::numeric_limits<float>::infinity())==0.f);
    for(int L=1;L<=100;++L){
        const int Tiers[]={LootTier(L,false,false),LootTier(L,true,false),LootTier(L,false,true)};
        for(int Tier:Tiers){
            const auto Stats=BuildPrimary(L,Tier,Tier,Tier);
            const double HeroHP=100.0+HealthBonus(Stats.Stamina);
            for(int Style=0;Style<WeaponStyleCount;++Style){
                const auto Cycle=NeutralMeleeCycle(L,Tier,Style);
                const double DPS=Cycle.Primary/Cycle.Seconds;
                for(const auto& B:Builds){
                    const float NoShield=EquipmentMitigation(Tier,B.Ward,B.Rarity,B.Versatility,B.Pieces,B.Legendary,0.f);
                    for(int Shield=0;Shield<=4;++Shield){
                        const float Protection=ShieldCompatibleWeapon(Style)?ShieldMitigation(Shield,Tier):0.f;
                        const float Armor=EquipmentMitigation(Tier,B.Ward,B.Rarity,B.Versatility,B.Pieces,B.Legendary,Protection);
                        assert(Armor>=NoShield&&Armor<=EquipmentArmorCeiling);
                        assert(Armor-NoShield<=Protection+0.000001f);
                        if(!ShieldCompatibleWeapon(Style)||Shield==0)assert(Armor==NoShield);
                        const double EHP=HeroHP/(1.0-Armor);
                        assert(std::isfinite(EHP)&&EHP>=HeroHP);
                        assert(EHP<=HeroHP/(1.0-EquipmentArmorCeiling)+0.000001);
                        double LastTTK=0,LastSurvival=0;
                        for(int Rank=0;Rank<3;++Rank){
                            const double EnemyHP=HealthFixtures[Rank]*EnemyHealthScaleBps(L,Rank!=0)*0.0001;
                            const double Incoming=DamageFixtures[Rank]*EnemyDamageScaleBps(L)*0.0001;
                            const double Actual=Incoming*(1.0-Armor);
                            const double TTK=EnemyHP/DPS;
                            const double Survival=HeroHP/Actual*1.3;
                            assert(std::isfinite(TTK)&&TTK>LastTTK);
                            assert(std::isfinite(Survival)&&Survival>0);
                            if(Rank>0)assert(Survival<LastSurvival);
                            assert(Actual>0&&Actual<=Incoming);
                            assert(std::isfinite(Survival/TTK)&&Survival/TTK>0);
                            LastTTK=TTK;LastSurvival=Survival;
                            ++Cases;
                        }
                    }
                }
            }
        }
    }
    assert(Cases==108000);
    std::printf("Passive defense and enemy endurance matrix: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Spell splash policy only: actual overlap, LOS and callback safety require UE.
static void TestSpellSplashBalance(){
    using namespace MoonfallAttributes;
    using namespace MoonfallSpellBook;
    static_assert(Splash(0).Cap==1&&Splash(4).Cap==2&&Splash(3).Cap==0);
    static_assert(SplashScale(0,1)==0.f&&SplashScale(4,2)==0.f);
    static_assert(SplashScale(-1,0)==0.f&&SplashScale(4,-1)==0.f);
    for(int Primary=-1;Primary<=14;++Primary)
     for(int Secondary=-1;Secondary<=14;++Secondary)
      for(int Flags=0;Flags<8;++Flags){
       const bool PD=(Flags&1)!=0,SD=(Flags&2)!=0,Owner=(Flags&4)!=0;
       assert(SameSplashEncounter(PD,SD,Owner,Primary,Secondary)==
          ((!PD&&!SD)||(PD&&SD&&Owner&&Primary>=0&&Primary<14&&Primary==Secondary)));
      }
    unsigned Cases=0;
    for(int L=1;L<=100;++L){
        const int Tiers[]={LootTier(L,false,false),LootTier(L,true,false),LootTier(L,false,true)};
        for(int Tier:Tiers){
            const auto Stats=BuildPrimary(L,Tier,Tier,Tier);
            for(int School=0;School<SpellCount;++School){
                const auto Policy=Splash(School);
                for(int Multiplier=1;Multiplier<=2;++Multiplier){
                    const float Raw=(18.f+School*5.f)*Multiplier*LevelSpellPowerMultiplier(L)
                        *(1.f+WeaponTierSpellBonus(Tier))*(1.f+SpellBonusBps(Stats.Intellect)*0.0001f);
                    const double Primary=Spells[School].bHealing?0.0:SpellHitDamage(Raw,float(Multiplier));
                    double Previous=0;
                    for(int Targets=1;Targets<=8;++Targets){
                        double Total=Primary;
                        for(int I=0;I<Targets-1&&I<Policy.Cap;++I)
                            Total+=Primary*SplashScale(School,I);
                        assert(std::isfinite(Total)&&Total>=Previous&&Total>=Primary);
                        assert(Total<=Primary*1.600001);
                        if(Targets==1||Policy.Cap==0)assert(Total==Primary);
                        if(Targets>Policy.Cap+1)assert(Total==Previous);
                        assert(Spells[School].ManaCost*Multiplier>0);
                        Previous=Total;
                        ++Cases;
                    }
                }
            }
        }
    }
    assert(Cases==28800);
    std::printf("Spell splash policy matrix: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Authored affinity policy: neutral defaults preserve damage. Each target
// has its own rating; healing and invalid school IDs never use resistances.
static void TestElementalAffinity(){
    using namespace MoonfallAttributes;
    using namespace MoonfallSpellBook;
    static_assert(ResistanceMultiplier(0,0)==1.f);
    static_assert(ResistanceMultiplier(3,3000)==1.f);
    static_assert(ResistanceMultiplier(-1,3000)==1.f);
    static_assert(ResistanceMultiplier(6,-2000)==1.f);
    const int Ratings[]={-100000,-2000,-1000,0,1000,2000,3000,100000};
    unsigned Cases=0;
    for(int L=1;L<=100;++L){
        const int Tiers[]={LootTier(L,false,false),LootTier(L,true,false),LootTier(L,false,true)};
        for(int Tier:Tiers){
            const auto Stats=BuildPrimary(L,Tier,Tier,Tier);
            for(int School=0;School<SpellCount;++School){
                for(int Multiplier=1;Multiplier<=2;++Multiplier){
                    const float Raw=(18.f+School*5.f)*Multiplier*LevelSpellPowerMultiplier(L)
                        *(1.f+WeaponTierSpellBonus(Tier))*(1.f+SpellBonusBps(Stats.Intellect)*0.0001f);
                    const float Neutral=SpellHitDamage(Raw,float(Multiplier));
                    float Previous=std::numeric_limits<float>::max();
                    for(int Rating:Ratings){
                        const float Factor=ResistanceMultiplier(School,Rating);
                        assert(Factor>=0.699999f&&Factor<=1.200001f);
                        const float Damage=SpellHitDamage(Raw*Factor,float(Multiplier));
                        assert(std::isfinite(Damage)&&Damage>0&&Damage<=Previous);
                        if(Rating==0||School==3)assert(Damage==Neutral);
                        if(Rating>0)assert(Damage<=Neutral);
                        if(Rating<0)assert(Damage>=Neutral);
                        const float SplashDamage=SpellHitDamage(Raw*Factor,float(Multiplier));
                        assert(SplashDamage<=650.f*Multiplier);
                        for(int I=0;I<Splash(School).Cap;++I)
                            assert(SplashDamage*SplashScale(School,I)<=650.f*Multiplier*SplashScale(School,I));
                        Previous=Damage;
                        ++Cases;
                    }
                }
            }
        }
    }
    assert(Cases==28800);
    std::printf("Elemental affinity matrix: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Verify elemental marks over every pair of schools, timing boundary and
// boss category. This is a pure state-machine test, not native combat.
static void TestElementalReactions(){
    using namespace MoonfallSpellBook;
    const float Times[]={0.f,0.1f,2.999f,3.f,3.001f,10.f};
    unsigned Cases=0;
    for(int First=-1;First<=6;++First)
        for(int Second=-1;Second<=6;++Second)
            for(bool Boss:{false,true})
                for(float T:Times){
                    FElementMark Mark{};
                    CommitElementMark(Mark,First,0.f,Boss);
                    const int Lo=First<Second?First:Second,Hi=First<Second?Second:First;
                    // All ten unordered hostile school pairs; independent of ReactionPair.
                    const bool Pair=(Lo==0&&(Hi==1||Hi==2||Hi==4||Hi==5))
                        ||(Lo==1&&(Hi==2||Hi==4||Hi==5))
                        ||(Lo==2&&(Hi==4||Hi==5))||(Lo==4&&Hi==5);
                    const auto Kind=ReactionPair(First,Second);
                    assert((Kind!=ReactionId::None)==Pair);
                    assert(Kind==ReactionPair(Second,First));
                    assert((ReactionName(Kind)[0]!='\0')==Pair);
                    const bool React=Pair&&T<3.f;
                    const float Multiplier=ReactionMultiplier(Mark,Second,T,Boss);
                    assert(Multiplier==(React?(Boss?1.05f:1.10f):1.f));
                    CommitElementMark(Mark,Second,T,Boss);
                    if(React)assert(Mark.School==-1&&!MarkActive(Mark,T));
                    else if(IsReactionSchool(Second))assert(Mark.School==Second&&MarkActive(Mark,T));
                    assert(ReactionMultiplier(Mark,Second,T,Boss)==1.f);
                    ++Cases;
                }
    assert(Cases==768);
    FElementMark Invalid{1,std::numeric_limits<float>::infinity()};
    assert(ReactionMultiplier(Invalid,0,0.f,false)==1.f);
    assert(!MarkActive({1,100.f},0.f));
    FElementMark Empty{};
    CommitElementMark(Empty,0,std::numeric_limits<float>::quiet_NaN(),false);
    assert(Empty.School==-1);
    std::printf("Elemental reaction state matrix: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Boss progression policy: phases never rewind and lethal hits do not
// schedule a new phase. Exact thresholds preserve the live float semantics.
static void TestBossPhaseTransitions(){
    using namespace MoonfallBossPhase;
    static_assert(SignatureInterval(1)==4&&SignatureInterval(2)==3&&SignatureInterval(3)==2);
    assert(Resolve(1,66.f,100.f)==2);
    assert(Resolve(1,33.f,100.f)==3);
    assert(Resolve(1,66.01f,100.f)==1);
    assert(Resolve(1,33.01f,100.f)==2);
    assert(Resolve(3,100.f,100.f)==3);
    assert(Resolve(1,0.f,100.f)==1);
    assert(Resolve(2,std::numeric_limits<float>::quiet_NaN(),100.f)==2);
    assert(Resolve(1,50.f,0.f)==1);
    unsigned Cases=0;
    for(int L=1;L<=100;++L){
        const float MaxHP=400.f*MoonfallAttributes::EnemyHealthScaleBps(L,true)*0.0001f;
        for(int Current=1;Current<=3;++Current){
            for(int Pct=0;Pct<=100;++Pct){
                const float HP=MaxHP*Pct*0.01f;
                const int Next=Resolve(Current,HP,MaxHP);
                assert(Next>=Current&&Next<=3);
                if(Pct==0||Pct>66)assert(Next==Current);
                if(Pct>0&&Pct<33)assert(Next==3);
                if(Pct>33&&Pct<66)assert(Next==(Current>2?Current:2));
                ++Cases;
            }
        }
    }
    assert(Cases==30300);
    for(float Now:{0.f,1.f,100.f,1000.f}){
        assert(RecoveryDeadline(Now,Now-1.f,Now-1.f)==Now+TransitionSeconds);
        assert(RecoveryDeadline(Now,Now+4.f,Now-1.f)==Now+4.f);
        assert(RecoveryDeadline(Now,Now,Now+5.f)==Now+5.f+0.35f);
        assert(RecoveryDeadline(Now,std::numeric_limits<float>::quiet_NaN(),Now)==Now+TransitionSeconds);
    }
    std::printf("Boss phase transition matrix: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Exhaust every possible roll and preferred-pattern value over repeated
// basic attack cycles. Special overrides are simulated by skipping commit.
static void TestBossBasicVariety(){
    using namespace MoonfallBossPhase;
    unsigned Cases=0;
    for(int Count=3;Count<=4;++Count)
        for(unsigned Seed=0;Seed<12;++Seed)
            for(int Preferred=-1;Preferred<4;++Preferred){
                FBasicBag Bag{};
                int Last=-1;
                for(int Cycle=0;Cycle<20;++Cycle){
                    unsigned Seen=0;
                    for(int I=0;I<Count;++I){
                        const unsigned Choices=BasicChoices(Bag,Count,Last);
                        const int Pick=ChooseBasic(Choices,Seed+I+Cycle,Preferred);
                        assert(Pick>=0&&Pick<Count&&Pick!=Last);
                        assert((Choices&(1u<<Pick))!=0);
                        assert((Seen&(1u<<Pick))==0);
                        const unsigned Before=Bag.Remaining;
                        // Merely proposing a pattern cannot spend it.
                        assert(ChooseBasic(Choices,Seed+I+Cycle,Preferred)==Pick);
                        assert(Bag.Remaining==Before);
                        CommitBasic(Bag,Pick);
                        Seen|=1u<<Pick;Last=Pick;
                        ++Cases;
                    }
                    assert(Seen==(1u<<Count)-1u&&Bag.Remaining==0);
                }
            }
    assert(Cases==8400);
    FBasicBag Phase{};
    CommitBasic(Phase,0);
    assert((BasicChoices(Phase,3,1)&2u)==0);
    assert((BasicChoices(Phase,4,1)&2u)==0);
    assert(BasicChoices(Phase,2,1)==0);
    for(int P=1;P<=3;++P)
      for(int Proposed=0;Proposed<=5;++Proposed)
        for(int Last=0;Last<=5;++Last){
          const int Move=RegionalSpecial(Proposed,Last,P);
          if(P==1||Proposed==0||Proposed!=Last) assert(Move==Proposed);
          else {assert(Move>=1&&Move<=(P==2?3:5));assert(Move!=Last);}
        }
    assert(RegionalSpecial(5,5,0)==5);
    assert(RegionalSpecial(6,6,3)==6);
    for(int Move=-1;Move<=6;++Move)
      for(int Heavy=0;Heavy<=1;++Heavy)
        for(float Multiplier:{.5f,1.f,2.f,2.1f,3.f}){
          const float Existing=Heavy&&Multiplier>2.f?1.f:0.f;
          const float Extra=RecoveryExtension(Multiplier,Heavy!=0,Move);
          assert(Extra>=Existing&&Extra<=1.1f);
          if(Move<=0||Move>5)assert(Extra==Existing);
          assert(Extra==std::fmax(Existing,SpecialRecovery(Move)));
        }
    assert(RecoveryExtension(.5f,true,2)==1.f);
    assert(RecoveryExtension(.5f,true,5)==1.10f);
    assert(RecoveryExtension(std::numeric_limits<float>::quiet_NaN(),true,0)==0.f);
    for(int Opener=0;Opener<=5;++Opener)
      for(int Current=0;Current<=5;++Current)
        for(int Hit=0;Hit<=1;++Hit)
          for(int Posture=0;Posture<=1;++Posture)
            for(int Windup=0;Windup<=1;++Windup)
              for(int Transition=0;Transition<=1;++Transition)
                assert(CanContinueCombo(Opener,Current,10.f,Hit?11.f:10.f,
                    Posture?11.f:10.f,Windup?11.f:-1.f,Transition?11.f:10.f)==
                    (Opener>=2&&Opener<=4&&Opener==Current&&!Hit&&!Posture&&!Windup&&!Transition));
    const float Invalid=std::numeric_limits<float>::quiet_NaN();
    const float Infinite=std::numeric_limits<float>::infinity();
    assert(!CanContinueCombo(2,2,Invalid,0.f,0.f,-1.f,0.f));
    assert(!CanContinueCombo(2,2,10.f,Invalid,0.f,-1.f,0.f));
    assert(!CanContinueCombo(2,2,10.f,0.f,Invalid,-1.f,0.f));
    assert(!CanContinueCombo(2,2,10.f,0.f,0.f,Infinite,0.f));
    assert(!CanContinueCombo(2,2,10.f,0.f,0.f,-1.f,Invalid));
    assert(!CanContinueCombo(2,2,-1.f,-2.f,-2.f,-1.f,-2.f));
    assert(!CanContinueCombo(2,2,10.f,0.f,0.f,0.f,0.f));
    std::printf("Boss basic attack variety: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Check personality multipliers and resulting swept-step budgets.
static void TestEnemyPersonalities(){
    using namespace MoonfallPackTactics;
    static_assert(Personality(0,true).Chase==1.f);
    static_assert(Personality(1,true).Chase>1.f);
    static_assert(Personality(2,true).Flank>1.f);
    static_assert(Personality(3,true).Strafe>1.f);
    unsigned Cases=0;
    for(int Kind=-1;Kind<=4;++Kind)
        for(int Eligible=0;Eligible<2;++Eligible)
            for(unsigned Lane=0;Lane<8;++Lane)
                for(int Speed=0;Speed<=2000;Speed+=100)
                    for(int Tick=0;Tick<=10;++Tick){
                        const auto P=Personality(Kind,Eligible!=0);
                        if(!Eligible||Kind<1||Kind>3)
                            assert(P.Chase==1.f&&P.Flank==1.f&&P.Strafe==1.f);
                        const double Dt=Tick*0.01;
                        const double Step=std::fmin(2400.0,Speed*P.Chase)*Dt;
                        const double Flank=std::fmin(220.0,ApproachLaneDistance(Lane)*P.Flank);
                        const double Strafe=70.0*P.Strafe*Dt;
                        assert(std::isfinite(Step)&&Step>=0&&Step<=240.00001);
                        assert(Flank>=0&&Flank<=220);
                        assert(Strafe>=0&&Strafe<=9.0);
                        assert(ApproachLaneSign(Lane)==1.f||ApproachLaneSign(Lane)==-1.f);
                        ++Cases;
                    }
    assert(Cases==22176);
    std::printf("Enemy tactical personality matrix: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Validate automatic assignment independently from UObject ID distribution.
static void TestSpawnPersonalityDistribution(){
    using namespace MoonfallPackTactics;
    unsigned Cases=0;
    int Counts[4]={};
    for(unsigned Id=0;Id<1000;++Id){
        const int Automatic=SpawnPersonality(-1,true,false,Id);
        assert(Automatic>=0&&Automatic<=3);
        ++Counts[Automatic];
        for(int Requested=-3;Requested<=5;++Requested)
            for(int Eligible=0;Eligible<2;++Eligible)
                for(int Scout=0;Scout<2;++Scout){
                    const int P=SpawnPersonality(Requested,Eligible!=0,Scout!=0,Id);
                    assert(P>=0&&P<=3);
                    if(!Eligible||Requested<-1||Requested>3)assert(P==0);
                    else if(Requested>=0)assert(P==Requested);
                    else if(Scout)assert(P==2);
                    else assert(P==Automatic);
                    ++Cases;
                }
    }
    assert(Counts[0]==400&&Counts[1]==300&&Counts[2]==200&&Counts[3]==100);
    assert(Cases==36000);
    std::printf("Spawn personality policy: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Test coordination policy independently of native overlap and actor ordering.
static void TestPackCoordinationRecovery(){
    using namespace MoonfallPackTactics;
    unsigned Cases=0;
    for(unsigned Id=0;Id<32;++Id)
      for(int Allies=1;Allies<=8;++Allies)
        for(int Leader=0;Leader<=1;++Leader)
          for(int T=0;T<=100;++T){
            const float Base=AttackSlotDelay(Allies,Id);
            const float Delay=CoordinatedRetry(Base,T*0.02f,Leader!=0);
            assert(std::isfinite(Delay)&&Delay>=RoleAdjustedSlotDelay(Base,Leader!=0)&&Delay<=0.85f);
            if(T>=40)assert(Delay>=0.80f);
            ++Cases;
          }
    assert(Cases==51712);
    assert(CoordinatedRetry(0.f,1.f,false)==0.f);
    assert(CoordinatedRetry(0.4f,std::numeric_limits<float>::infinity(),false)==0.4f);
    for(int Self=0;Self<2;++Self)
      for(int Other=0;Other<2;++Other)
        for(int Same=0;Same<2;++Same)
          assert(SameParentGroup(Self!=0,Other!=0,Same!=0)==
            ((!Self&&!Other)||(Self&&Other&&Same)));
    for(int Kind=-1;Kind<=4;++Kind)
      for(int Distance=0;Distance<=200;++Distance)
        for(int T=0;T<=10;++T){
          const float Step=FormationYieldStep(Distance,145.f,T*0.01f,true,Kind);
          assert(std::isfinite(Step)&&Step>=0.f&&Step<=18.f);
          if(Distance<=145.f*0.65f||Distance>145||T==0)assert(Step==0.f);
          assert(FormationYieldStep(Distance,145.f,T*0.01f,false,Kind)==0.f);
          ++Cases;
        }
    assert(Cases==64978);
    std::printf("Pack coordination policy: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Specialized strikes are mathematical policy tests, not native combat.
static void TestEnemySpecializedStrikes(){
    using namespace MoonfallPackTactics;
    unsigned Cases=0;
    for(int PersonalityKind=-2;PersonalityKind<=5;++PersonalityKind)
      for(int Sequence=-1;Sequence<=100;++Sequence)
        for(int Eligible=0;Eligible<2;++Eligible)
          for(int Ranged=0;Ranged<2;++Ranged)
            for(int Caster=0;Caster<2;++Caster){
                const auto P=SpecializedStrike(PersonalityKind,Sequence,Eligible!=0,Ranged!=0,Caster!=0);
                const int ExpectedCadence=Ranged?(Caster?5:4):
                    PersonalityKind==1?3:PersonalityKind==2?4:PersonalityKind==3?5:0;
                assert(StrikeCadence(PersonalityKind,Ranged!=0,Caster!=0)==ExpectedCadence);
                const bool Active=Eligible&&Sequence>0&&ExpectedCadence>0
                    &&Sequence%ExpectedCadence==0;
                assert((P.Kind>0)==Active);
                if(Active){
                    assert(P.Windup>=0.8f&&P.Windup<=1.45f);
                    assert(P.Damage>=0.9f&&P.Damage<=1.8f);
                    assert(P.Range>=1.f&&P.Range<=1.35f);
                    if(Ranged){
                        assert(P.Kind==(Caster?5:4)&&P.Range==1.f);
                        assert(P.Damage<=(Caster?1.f:1.1f));
                    }else assert(P.Kind==PersonalityKind);
                }else assert(P.Windup==0.f&&P.Damage==0.f&&P.Range==0.f);
                ++Cases;
            }
    assert(Cases==6528);
    std::printf("Specialized enemy attack policy: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Pure healing policy checks, not native encounter or line-of-sight tests.
static void TestEnemySupportHealing(){
    using namespace MoonfallPackTactics;
    static_assert(SupportAttempts==2&&SupportWindup==1.4f&&SupportRecovery==3.f);
    unsigned Cases=0;
    for(int Max=20;Max<=2000;Max+=20)
      for(int Percent=0;Percent<=110;++Percent)
        for(int Received=-1;Received<=2;++Received){
          const float HP=Max*Percent*0.01f;
          const float Heal=SupportHeal(HP,float(Max),Received);
          assert(std::isfinite(Heal)&&Heal>=0.f&&Heal<=80.f);
          assert(Heal<=Max*0.12f+0.00001f);
          if(Received!=0||Percent==0||Percent>55)assert(Heal==0.f);
          if(Received==0&&Percent>0&&Percent<55)assert(Heal>0.f&&HP+Heal<=Max);
          ++Cases;
        }
    assert(Cases==44400);
    for(int Size=0;Size<=12;++Size){
      int Supports=0;
      for(int Member=0;Member<Size;++Member){
        assert(!SupportSlot(Member,Size,true));
        if(SupportSlot(Member,Size,false))++Supports;
      }
      assert(Supports==(Size>=6?1:0));
    }
    assert(SupportHeal(std::numeric_limits<float>::quiet_NaN(),100.f,0)==0.f);
    assert(SupportHeal(20.f,std::numeric_limits<float>::infinity(),0)==0.f);
    assert(SupportHeal(10.f,100.f,1)==0.f);
    const FSupportPriority Critical{0.2f,10000.0,5u,true},Near{0.2f,5000.0,9u,true};
    assert(BetterSupport(Critical,{}));
    assert(BetterSupport(Near,Critical)&&!BetterSupport(Critical,Near));
    assert(BetterSupport({0.2f,5000.0,1u,true},Near));
    assert(!BetterSupport(Near,Near));
    assert(BetterSupport({0.1f,100000.0,99u,true},Near));
    assert(!BetterSupport({0.3f,0.0,0u,true},Near));
    assert(!BetterSupport({0.1f,302500.0,1u,true},{}));
    assert(!BetterSupport({std::numeric_limits<float>::quiet_NaN(),1.0,1u,true},{}));
    assert(!BetterSupport({0.1f,-1.0,1u,true},{}));
    std::printf("Enemy support healing policy: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Ward policy: one reception, four seconds, bounded damage absorption.
static void TestEnemySupportWards(){
    using namespace MoonfallPackTactics;
    unsigned Cases=0;
    for(int Max=20;Max<=2000;Max+=20)
      for(int Percent=0;Percent<=100;++Percent)
        for(int Received=-1;Received<=1;++Received)
          for(int Broken=0;Broken<2;++Broken){
            const float HP=Max*Percent*0.01f;
            const bool Allowed=CanSupportWard(HP,float(Max),Received,10.f,Broken?11.f:9.f);
            if(Received!=0||Broken||Percent<=54||Percent>=86)assert(!Allowed);
            if(Received==0&&!Broken&&Percent>=56&&Percent<=84)assert(Allowed);
            ++Cases;
          }
    assert(Cases==60600);
    assert(!CanSupportWard(70.f,100.f,0,std::numeric_limits<float>::quiet_NaN(),0.f));
    assert(!CanSupportWard(70.f,100.f,0,1.f,std::numeric_limits<float>::infinity()));
    const float Times[]={0.f,0.01f,1.f,2.f,3.f,3.99f,4.f,4.01f,10.f};
    for(int Damage=1;Damage<=200;++Damage)
      for(float Now:Times)
        for(int Eligible=0;Eligible<2;++Eligible){
            const float Result=WardDamage(float(Damage),Now,4.f,Eligible!=0);
            assert(std::isfinite(Result)&&Result>=Damage*0.75f-0.00001f&&Result<=Damage);
            assert(Damage-Result<=40.f);
            if(!Eligible||Now>=4.f)assert(Result==Damage);
            else assert(Result<Damage);
            ++Cases;
        }
    assert(Cases==64200);
    assert(WardDamage(100.f,0.f,100.f,true)==100.f);
    assert(WardDamage(100.f,0.f,std::numeric_limits<float>::infinity(),true)==100.f);
    std::printf("Enemy support ward policy: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Debuff policy only: native movement and attack timing remain integration tests.
static void TestElementalDebuffs(){
    using namespace MoonfallSpellBook;
    unsigned Cases=0;
    const float Times[]={0.f,0.1f,1.f,2.99f,3.f,3.01f,10.f};
    for(int First=-1;First<=6;++First)
      for(int Second=-1;Second<=6;++Second)
        for(int Eligible=0;Eligible<2;++Eligible)
          for(float T:Times){
            FDebuffs D{};
            CommitDebuff(D,First,0.f,Eligible!=0);
            assert(ChillScale(D,T,Eligible!=0)==(Eligible&&First==1&&T<3.f?0.80f:1.f));
            assert(WeakenScale(D,T,Eligible!=0)==(Eligible&&First==5&&T<3.f?0.90f:1.f));
            CommitDebuff(D,Second,T,Eligible!=0);
            const bool Chill=Eligible&&(Second==1||(First==1&&T<3.f));
            const bool Weak=Eligible&&(Second==5||(First==5&&T<3.f));
            assert(ChillScale(D,T,Eligible!=0)==(Chill?0.80f:1.f));
            assert(WeakenScale(D,T,Eligible!=0)==(Weak?0.90f:1.f));
            assert(ChillScale(D,T,false)==1.f&&WeakenScale(D,T,false)==1.f);
            assert(ChillScale(D,T+3.01f,true)==1.f&&WeakenScale(D,T+3.01f,true)==1.f);
            ++Cases;
          }
    assert(Cases==896);
    FDebuffs D{};
    CommitDebuff(D,1,std::numeric_limits<float>::quiet_NaN(),true);
    assert(D.ChillUntil==-1.f);
    D.ChillUntil=100.f;
    assert(ChillScale(D,0.f,true)==1.f);
    D.WeakenUntil=std::numeric_limits<float>::infinity();
    assert(WeakenScale(D,0.f,true)==1.f);
    std::printf("Elemental debuff policy: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Arcane dispel only bypasses a live ward on an eligible primary hit.
static void TestArcaneWardDispel(){
    using namespace MoonfallPackTactics;
    const float Times[]={0.f,0.01f,1.f,2.f,3.f,3.99f,4.f,4.01f,10.f};
    unsigned Cases=0;
    for(int School=-1;School<=6;++School)
      for(float Now:Times)
        for(int Eligible=0;Eligible<2;++Eligible)
          for(int Damage=1;Damage<=200;++Damage){
            const bool Dispel=CanDispelWard(School,Now,4.f,Eligible!=0);
            assert(Dispel==(Eligible&&School==2&&Now<4.f));
            const float Result=WardDamage(float(Damage),Now,4.f,Eligible&&!Dispel);
            assert(Result>0.f&&Result<=Damage);
            if(Dispel||!Eligible||Now>=4.f)assert(Result==Damage);
            else assert(Result<Damage);
            ++Cases;
          }
    assert(Cases==28800);
    assert(!CanDispelWard(2,0.f,100.f,true));
    assert(!CanDispelWard(2,0.f,std::numeric_limits<float>::infinity(),true));
    assert(!CanDispelWard(2,std::numeric_limits<float>::quiet_NaN(),4.f,true));
    assert(!CanDispelWard(2,-1.f,4.f,true));
    std::printf("Arcane ward dispel policy: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Pure periodic policy tests; not a native combat or reward integration test.
static void TestElementalPeriodicDamage(){
    using namespace MoonfallSpellBook;
    unsigned Cases=0;
    for(int School=-1;School<=6;++School)
      for(int Damage=1;Damage<=200;++Damage)
        for(int Eligible=0;Eligible<2;++Eligible){
            FPeriodicState S{};
            const bool Applied=ApplyPeriodic(S,School,float(Damage),0.f,Eligible!=0);
            assert(Applied==(Eligible&&(School==0||School==1||School==5)));
            auto& E=School==0?S.Burn:School==1?S.Frost:S.Poison;
            if(Applied){
                const float Expected=std::fmin(School==0?8.f:School==1?5.f:6.f,Damage*(School==0?0.10f:School==1?0.06f:0.08f));
                assert(!ApplyPeriodic(S,School,float(Damage)*2.f,0.5f,true));
                assert(ConsumePeriodic(E,0.99f)==0.f);
                for(int Tick=1;Tick<=3;++Tick){
                    assert(ConsumePeriodic(E,float(Tick))==Expected);
                    assert(ConsumePeriodic(E,float(Tick))==0.f);
                }
                assert(E.Remaining==0);
                assert(ConsumePeriodic(E,3.5f)==0.f);
                assert(ApplyPeriodic(S,School,float(Damage),4.f,true));
            }else assert(E.Remaining==0);
            ++Cases;
        }
    for(int School:{0,1,5})
      for(int Damage=1;Damage<=200;++Damage)
        for(int Health=1;Health<=5;++Health){
            FPeriodicState S{};
            assert(ApplyPeriodic(S,School,float(Damage),0.f,true));
            auto& E=School==0?S.Burn:School==1?S.Frost:S.Poison;
            const float Tick=ConsumePeriodic(E,2.5f);
            assert(Tick>0.f&&E.Remaining==2);
            assert(ConsumePeriodic(E,2.5f)==0.f);
            const float Chip=PeriodicDamage(float(Health),Tick);
            assert(Chip>=0.f&&Chip<=Health&&Chip<=Tick);
            assert(ConsumePeriodic(E,4.f)==0.f&&E.Remaining==0);
            ++Cases;
        }
    assert(Cases==6200);
    FPeriodicState Both{};
    assert(ApplyPeriodic(Both,0,100.f,0.f,true));
    assert(ApplyPeriodic(Both,5,100.f,0.f,true));
    assert(ApplyPeriodic(Both,1,100.f,0.f,true));
    assert(ConsumePeriodic(Both.Burn,1.f)+ConsumePeriodic(Both.Poison,1.f)+ConsumePeriodic(Both.Frost,1.f)==19.f);
    assert(PeriodicDamage(5.f,14.f)==5.f);
    assert(PeriodicDamage(1.f,14.f)==1.f);
    assert(PeriodicDamage(0.25f,14.f)==0.25f);
    assert(PeriodicDamage(0.f,14.f)==0.f);
    assert(PeriodicDamage(5.f,5.f)==5.f);
    assert(PeriodicDamage(5.f,2.f)==2.f);
    assert(PeriodicDamage(5.f,std::numeric_limits<float>::infinity())==0.f);
    assert(!ApplyPeriodic(Both,0,std::numeric_limits<float>::infinity(),1.f,true));
    assert(!ApplyPeriodic(Both,0,100.f,std::numeric_limits<float>::quiet_NaN(),true));
    std::printf("Elemental periodic damage policy: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Freeze requires a repeat frost hit during chill, never refreshes while
// immune, and leaves the independent frostbite budget untouched.
static void TestFrostFreezeControl(){
    using namespace MoonfallSpellBook;
    unsigned Cases=0;
    for(int Eligible=0;Eligible<2;++Eligible)
      for(int First=-1;First<=6;++First)
        for(int Second=-1;Second<=6;++Second)
          for(int Step=1;Step<=40;++Step){
            const float Now=Step*0.1f;
            FDebuffs D{};
            CommitDebuff(D,First,0.f,Eligible!=0);
            assert(!Frozen(D,0.f,true));
            CommitDebuff(D,Second,Now,Eligible!=0);
            const bool Expected=Eligible&&First==1&&Second==1&&Now<3.f;
            assert(Frozen(D,Now,true)==Expected);
            assert(!Frozen(D,Now,false));
            assert(!Frozen(D,Now+0.86f,true));
            if(Expected){
              const float Deadline=D.FreezeUntil;
              CommitDebuff(D,1,Now+0.1f,true);
              assert(D.FreezeUntil==Deadline);
              CommitDebuff(D,1,Now+3.f,true);
              assert(!Frozen(D,Now+3.f,true));
              CommitDebuff(D,1,Now+5.f,true);
              assert(!Frozen(D,Now+5.f,true));
              CommitDebuff(D,1,Now+6.1f,true);
              assert(Frozen(D,Now+6.1f,true));
            }
            ++Cases;
          }
    assert(Cases==5120);
    FDebuffs D{};
    FPeriodicState P{};
    CommitDebuff(D,1,0.f,true);
    assert(ApplyPeriodic(P,1,100.f,0.f,true));
    CommitDebuff(D,1,1.f,true);
    assert(Frozen(D,1.f,true));
    assert(ChillScale(D,1.f,true)==0.80f);
    assert(ConsumePeriodic(P.Frost,1.f)==5.f);
    assert(PeriodicDamage(2.f,5.f)==2.f);
    assert(!ApplyPeriodic(P,1,100.f,1.f,true));
    assert(!Frozen(D,std::numeric_limits<float>::quiet_NaN(),true));
    std::printf("Frost freeze policy: %u scenario checks passed (not native gameplay).\n",Cases);
}
// Enumerate every combination of the seven status entries.
static void TestElementalStatusSnapshot(){
    using namespace MoonfallSpellBook;
    unsigned Cases=0;
    for(unsigned Mask=0;Mask<128;++Mask)
      for(int Eligible=0;Eligible<2;++Eligible)
        for(int Step=0;Step<=40;++Step){
            FDebuffs D{};
            FPeriodicState P{};
            if(Mask&1u)D.FreezeUntil=0.85f;
            if(Mask&2u)D.ChillUntil=3.f;
            if(Mask&4u)assert(ApplyPeriodic(P,0,100.f,0.f,true));
            if(Mask&8u)assert(ApplyPeriodic(P,5,100.f,0.f,true));
            if(Mask&16u)assert(ApplyPeriodic(P,1,100.f,0.f,true));
            if(Mask&32u)D.WeakenUntil=3.f;
            const float Now=Step*0.1f;
            const auto S=StatusSnapshot(D,P,Now,Eligible!=0,(Mask&64u)!=0,4.f);
            unsigned Expected=0;
            if(Eligible){
             if(Now<0.85f)Expected|=Mask&1u;
             if(Now<3.f)Expected|=Mask&(2u|32u);
             if(Now<4.f)Expected|=Mask&(4u|8u|16u|64u);
            }
            unsigned Seen=0;
            assert(S.Count>=0&&S.Count<=7);
            for(int I=0;I<S.Count;++I){
             const auto& E=S.Entries[I];
             const unsigned Bit=1u<<static_cast<unsigned>(E.Id);
             assert(!(Seen&Bit));
             Seen|=Bit;
             assert(std::isfinite(E.Seconds)&&E.Seconds>0.f&&E.Seconds<=E.Duration+0.001f);
            }
            assert(Seen==Expected);
            ++Cases;
        }
    assert(Cases==10496);
    FDebuffs D{};
    FPeriodicState P{};
    D.ChillUntil=100.f;
    assert(StatusSnapshot(D,P,0.f,true,true,100.f).Count==0);
    assert(StatusSnapshot(D,P,std::numeric_limits<float>::quiet_NaN(),true,true,4.f).Count==0);
    std::printf("Elemental HUD status policy: %u cases (not native rendering).\n",Cases);
}
// Verify pair identity and a single resistance/soft-cap pass at high raw damage.
static void TestExpandedReactionDamage(){
    using namespace MoonfallSpellBook;
    using namespace MoonfallAttributes;
    unsigned Cases=0;
    for(int A=0;A<6;++A)
      for(int B=0;B<6;++B)
        for(int Rating=-2000;Rating<=3000;Rating+=500)
          for(int Raw=50;Raw<=1500;Raw+=50)
            for(int Cast=1;Cast<=2;++Cast){
              FElementMark M{};
              CommitElementMark(M,A,0.f,false);
              const float R=ResistanceMultiplier(B,Rating);
              const float Combo=ReactionMultiplier(M,B,1.f,false);
              const float Neutral=SpellHitDamage(Raw*R,float(Cast));
              const float Reacted=SpellHitDamage(Raw*R*Combo,float(Cast));
              assert(Reacted>=Neutral&&Reacted<=650.f*Cast);
              if(ReactionPair(A,B)==ReactionId::None)assert(Reacted==Neutral);
              for(int I=0;I<Splash(B).Cap;++I){
                const float Secondary=Neutral*SplashScale(B,I);
                assert(Secondary>=0.f&&Secondary<=650.f*Cast*SplashScale(B,I));
              }
              ++Cases;
            }
    assert(Cases==23760);
    std::printf("Expanded elemental reaction damage policy: %u cases.\n",Cases);
}
// Reaction effects respect the original periodic budget and freeze immunity.
static void TestSpecializedReactionEffects(){
    using namespace MoonfallSpellBook;
    unsigned Cases=0;
    for(int Kind=0;Kind<=6;++Kind)
      for(int Damage=1;Damage<=200;++Damage)
        for(int Eligible=0;Eligible<2;++Eligible)
          for(int Existing=0;Existing<2;++Existing){
            FDebuffs D{};
            FPeriodicState P{};
            if(Existing){
              ApplyPeriodic(P,0,float(Damage),0.f,true);
              ApplyPeriodic(P,1,float(Damage),0.f,true);
              ApplyPeriodic(P,5,float(Damage),0.f,true);
              TryFreeze(D,0.f,true);
            }
            const auto Before=P;
            const auto Effect=ApplyReactionEffect(static_cast<ReactionId>(Kind),D,P,float(Damage),1.f,Eligible!=0);
            assert(Effect.RecoverySeconds==(Eligible&&Kind==5?0.65f:0.f));
            assert(Frozen(D,1.f,true)==(Eligible&&Kind==2&&!Existing));
            assert(D.ChillUntil==(Eligible&&(Kind==1||Kind==2)?4.f:-1.f));
            assert(D.WeakenUntil==(Eligible&&Kind==6?4.f:-1.f));
            assert(P.Burn.Damage<=8.f&&P.Frost.Damage<=5.f&&P.Poison.Damage<=6.f);
            if(Existing){
              assert(P.Burn.Remaining==Before.Burn.Remaining&&P.Burn.Until==Before.Burn.Until);
              assert(P.Frost.Remaining==Before.Frost.Remaining&&P.Frost.Until==Before.Frost.Until);
              assert(P.Poison.Remaining==Before.Poison.Remaining&&P.Poison.Until==Before.Poison.Until);
            }else{
              assert((P.Burn.Remaining>0)==(Eligible&&(Kind==3||Kind==4)));
              assert((P.Frost.Remaining>0)==(Eligible&&Kind==1));
              assert((P.Poison.Remaining>0)==(Eligible&&(Kind==4||Kind==6)));
            }
            if(!Eligible)assert(!Effect.PeriodicChanged);
            ++Cases;
          }
    assert(Cases==5600);
    std::printf("Specialized elemental reaction policy: %u cases.\n",Cases);
}
// Native dungeon style profiles must keep each damage school viable.
static void TestRegionalElementalAffinities(){
    using namespace MoonfallSpellBook;
    using namespace MoonfallAttributes;
    unsigned Cases=0;
    for(int Zone=-1;Zone<=6;++Zone)
      for(int School=-1;School<=6;++School)
        for(int Rank=0;Rank<3;++Rank)
          for(int Raw=25;Raw<=1000;Raw+=25)
            for(int Cast=1;Cast<=2;++Cast){
              const int Rating=RegionalResistance(Zone,School,Rank==1,Rank==2);
              const float Factor=ResistanceMultiplier(School,Rating);
              assert(Rating>=-1500&&Rating<=2000);
              assert(Factor>=0.799999f&&Factor<=1.150001f);
              if(Zone<0||Zone>=6||School<0||School>=6||School==3)assert(Rating==0&&Factor==1.f);
              const float Neutral=SpellHitDamage(float(Raw),float(Cast));
              const float Hit=SpellHitDamage(Raw*Factor,float(Cast));
              assert(Hit>0.f&&Hit<=650.f*Cast);
              if(Rating>0)assert(Hit<=Neutral);
              if(Rating<0)assert(Hit>=Neutral);
              if(Rating==0)assert(Hit==Neutral);
              ++Cases;
            }
    assert(Cases==15360);
    for(int Zone=0;Zone<6;++Zone){
      int Strong=0,Weak=0;
      for(int School=0;School<6;++School){
        const int Boss=RegionalResistance(Zone,School,true,true);
        assert(RegionalResistance(Zone,School,false,false)==Boss/2);
        assert(RegionalResistance(Zone,School,true,false)==Boss*3/4);
        Strong+=Boss>0;Weak+=Boss<0;
      }
      assert(Strong>=1&&Weak==1);
    }
    static_assert(RegionalResistance(0,1,true,true)==-1500);
    static_assert(RegionalResistance(2,0,true,true)==-1500);
    std::printf("Regional elemental affinity policy: %u cases.\n",Cases);
}
// Separate school XP shares the existing ten-rank curve and never mutates general mastery.
static void TestElementalSchoolMastery(){
    using namespace MoonfallSkillMastery;
    unsigned Cases=0;
    for(int School=-1;School<=6;++School)
      for(int RankIndex=0;RankIndex<=MaxRank;++RankIndex)
        for(int ChallengeIndex=0;ChallengeIndex<3;++ChallengeIndex)
          for(int Confirmed=0;Confirmed<2;++Confirmed){
            State S{};
            if(IsHostileSchool(School))S.ElementXP[School]=RankThresholds[RankIndex];
            State Next=S;
            const auto C=static_cast<Challenge>(ChallengeIndex);
            const bool Expected=Confirmed&&IsHostileSchool(School)&&RankIndex<MaxRank;
            assert(TryAwardElementVictory(S,School,Confirmed!=0,Next,C)==Expected);
            assert(Next.XP==S.XP&&Next.Collected==S.Collected&&Valid(Next));
            for(int I=0;I<6;++I)
              if(I!=School||!Expected)assert(Next.ElementXP[I]==S.ElementXP[I]);
            if(Expected)assert(Next.ElementXP[School]==SaturatingXP(S.ElementXP[School],12*VictoryMultiplier(C)));
            if(IsHostileSchool(School))assert(ElementBonusBps(S,School)==RankIndex*50);
            else assert(ElementBonusBps(S,School)==0);
            ++Cases;
          }
    assert(Cases==528);
    State S{};S.ElementXP[3]=MaxXP+1;assert(!Valid(S));
    std::printf("Elemental school mastery policy: %u cases.\n",Cases);
}
static void TestRestorationMastery(){
 using namespace MoonfallSkillMastery;
 unsigned Cases=0;
 for(int R=0;R<=MaxRank;++R)
  for(int Max=50;Max<=500;Max+=50)
   for(int Heal=0;Heal<=100;Heal+=2)
    for(int Combat=0;Combat<=1;++Combat)
     for(int Ready=0;Ready<=1;++Ready){
      State S{};S.ElementXP[3]=RankThresholds[R];
      State Next=S;
      const bool Expected=Combat&&Ready&&R<MaxRank&&Heal>=8&&Heal<=Max&&Heal>=Max*0.1f;
      assert(TryAwardRestoration(S,float(Heal),float(Max),Combat!=0,10.f,Ready?10.f:11.f,Next)==Expected);
      assert(Next.ElementXP[3]==(Expected?SaturatingXP(S.ElementXP[3],4):S.ElementXP[3]));
      assert(Next.XP==S.XP&&Next.Collected==S.Collected);
      for(int I=0;I<6;++I)if(I!=3)assert(Next.ElementXP[I]==0);
      assert(ElementBonusBps(S,3)==R*50);
      ++Cases;
     }
 assert(Cases==22440);
 State S{},Next{};
 assert(!TryAwardRestoration(S,std::numeric_limits<float>::quiet_NaN(),100.f,true,10.f,0.f,Next));
 assert(!TryAwardRestoration(S,20.f,100.f,true,10.f,18.f,Next));
 assert(!TryAwardElementVictory(S,3,true,Next,Challenge::Standard));
 std::printf("Restoration mastery policy: %u cases.\n",Cases);
}
static void TestElementalMasterySpecializations(){
 using namespace MoonfallSpellBook;
 unsigned Cases=0;
 for(int Rank=-1;Rank<=11;++Rank)
  for(int School=-1;School<=6;++School)
   for(int Rating=-2000;Rating<=3000;Rating+=125){
    const int Tier=Rank<3||Rank>10?0:Rank>=10?4:Rank>=7?3:Rank>=5?2:1;
    assert(SpecializationTier(Rank)==Tier);
    assert(PeriodicMasteryScale(School,Rank)==(School==0||School==5?1.f+0.05f*Tier:1.f));
    assert(StormMasterySplash(School,Rank)==(School==4?1.f+0.05f*Tier:1.f));
    assert(FrostMasterySlow(Rank)>=0.20f&&FrostMasterySlow(Rank)<=0.300001f);
    FDebuffs D{};CommitDebuff(D,1,0.f,true);D.ChillSlow=FrostMasterySlow(Rank);
    assert(std::fabs(ChillScale(D,1.f,true)-(1.f-FrostMasterySlow(Rank)))<0.00001f);
    const int Effective=ArcaneMasteryResistance(School,Rating,Rank);
    if(School!=2||Rating<=0)assert(Effective==Rating);
    else assert(Effective>=0&&Effective<=Rating&&Rating-Effective<=500);
    assert(RestorationMasteryScale(Rank)==1.f+0.01f*Tier);
    ++Cases;
   }
 assert(Cases==4264);
 for(int B=0;B<=8;++B)
  for(int F=0;F<=5;++F)
   for(int P=0;P<=6;++P){
    const int Winner=PeriodicVictorySchool(float(B),float(F),float(P));
    if(B+F+P==0)assert(Winner==-1);
    else if(B>=F&&B>=P)assert(Winner==0);
    else if(F>=P)assert(Winner==1);
    else assert(Winner==5);
   }
 assert(PeriodicVictorySchool(-1.f,0.f,0.f)==-1);
 assert(PeriodicVictorySchool(std::numeric_limits<float>::quiet_NaN(),1.f,1.f)==-1);
}
static void TestSpellbookMasteryDetails(){
 using namespace MoonfallSpellBook;
 unsigned Cases=0,Expanded=0;
 for(int W=320;W<=2560;W+=40)
  for(int H=280;H<=1440;H+=40)
   for(int Open=0;Open<=1;++Open){
    const auto L=Layout(float(W),float(H),Open!=0);
    if(HasMasteryDetails(L)){
     assert(HasFullDetails(L)&&HasCompactReadiness(L));
     assert(L.DetailsY+142.f<=L.EquipY);
     assert(ReadinessY(L)+ReadinessLineGap(L)<L.DetailsY+96.f);
     ++Expanded;
    }
    ++Cases;
   }
 assert(Cases==3420&&Expanded>0);
 for(int Rank=-1;Rank<=11;++Rank){
  const int Next=NextSpecializationRank(Rank);
  if(Rank<0||Rank>=10)assert(Next==0);
  else {
   assert(Next>Rank&&(Next==3||Next==5||Next==7||Next==10));
   assert(SpecializationTier(Next)==SpecializationTier(Rank)+1);
  }
 }
}
static void TestCriticalSchoolEffects(){
 using namespace MoonfallSpellBook;
 unsigned Cases=0;
 for(int School=-1;School<=6;++School)
  for(int Critical=0;Critical<2;++Critical)
   for(int Rarity=-1;Rarity<=6;++Rarity)
    for(int Eligible=0;Eligible<2;++Eligible)
     for(int Rank=0;Rank<=10;++Rank){
      const auto E=CriticalSchoolEffect(School,Critical!=0,Rarity,Eligible!=0);
      const bool Active=Critical&&Eligible;
      const float Bonus=0.10f+0.02f*MoonfallAttributes::Clamp(Rarity,0,5);
      assert(E.PeriodicScale==(Active&&(School==0||School==5)?1.f+Bonus:1.f));
      assert(E.SplashScale==(Active&&School==4?1.f+Bonus:1.f));
      assert(E.Freeze==(Active&&School==1));
      assert(E.RecoverySeconds>=0.f&&E.RecoverySeconds<=0.650001f);
      assert((E.RecoverySeconds>0.f)==(Active&&School==2));
      FDebuffs D{};
      assert(CommitCriticalFreeze(D,0.f,E,true)==E.Freeze);
      assert(!CommitCriticalFreeze(D,0.5f,E,true));
      assert(!CommitCriticalFreeze(D,1.f,E,false));
      assert(CommitCriticalFreeze(D,6.f,E,true)==E.Freeze);
      FPeriodicState P{};
      if(School==0||School==5){
       assert(ApplyPeriodic(P,School,100.f*PeriodicMasteryScale(School,Rank)*E.PeriodicScale,0.f,true));
       assert(P.Burn.Damage<=8.f&&P.Poison.Damage<=6.f);
       assert(!ApplyPeriodic(P,School,200.f,0.5f,true));
      }
      for(int I=0;I<Splash(School).Cap;++I)
       assert(SplashScale(School,I)*StormMasterySplash(School,Rank)*E.SplashScale<=0.576001f);
      ++Cases;
     }
 assert(Cases==2816);
}
static void TestMagicalWeaponAttunement(){
 using namespace MoonfallSpellBook;
 unsigned Cases=0;
 for(int School=-1;School<=6;++School)
  for(int Trait=-1;Trait<=4;++Trait)
   for(int Tier:{0,1,20,25,26})
    for(int Rarity=-1;Rarity<=6;++Rarity)
     for(int Pieces=0;Pieces<=5;++Pieces){
      const auto A=WeaponAttunement(School,Trait,Tier,Rarity,Pieces);
      const bool Valid=School>=0&&School<6&&Tier>0&&Tier<=25&&Rarity>=0&&Rarity<=5;
      const float Strength=Valid?0.005f*Rarity:0.f;
      const float Set=Pieces>=4?0.04f:Pieces>=2?0.02f:0.f;
      assert(std::fabs(A.Primary-(1.f+(Valid&&Trait==1&&(School==0||School==4)?Strength:Valid&&Trait==3&&School==2?Strength+Set:0.f)))<0.00001f);
      assert(std::fabs(A.Periodic-(1.f+(Valid&&Trait==3&&(School==0||School==1||School==5)?Strength+Set:0.f)))<0.00001f);
      assert(std::fabs(A.Splash-(1.f+(Valid&&Trait==3&&School==4?Strength+Set:0.f)))<0.00001f);
      assert(std::fabs(A.Healing-(1.f+(Valid&&School==3?(Trait==2?Strength:Trait==3?Strength+Set:0.f):0.f)))<0.00001f);
      assert(A.Primary<=1.065001f&&A.Periodic<=1.065001f&&A.Splash<=1.065001f&&A.Healing<=1.065001f);
      ++Cases;
     }
 assert(Cases==11520);
}
static void TestMagicalWeaponMovesets(){
 using namespace MoonfallOmniattack;
 using namespace MoonfallSpellBook;
 static_assert(WeaponStyleCount==8);
 unsigned Cases=0;
 for(int Style=-1;Style<=8;++Style)
  for(int School=-1;School<=6;++School)
   for(int Angle=0;Angle<4;++Angle)
    for(int Rank=0;Rank<=10;++Rank){
     const auto W=WeaponStyle(Style);
     const auto Attack=StyledProfile(Angle,Style);
     const auto M=MagicalMoveset(Style,School);
     assert(W.Damage>0.f&&W.Recovery>0.f&&W.Reach>0.f);
     assert(Attack.DamageScale>0.f&&Attack.RecoveryScale>0.f);
     assert(M.Primary>=1.f&&M.Primary<=1.04f);
     assert(M.Periodic>=1.f&&M.Periodic<=1.04f);
     assert(M.Splash>=1.f&&M.Splash<=1.04f);
     assert(M.Healing>=1.f&&M.Healing<=1.05f);
     if(Style<4||Style>=8||School<0||School>=6)
      assert(M.Primary==1.f&&M.Periodic==1.f&&M.Splash==1.f&&M.Healing==1.f);
     const float Hit=MoonfallAttributes::SpellHitDamage(100.f*(1.f+Rank*0.005f)*M.Primary,1.f);
     assert(Hit>0.f&&Hit<=650.f);
     assert(ShieldCompatibleWeapon(Style)==(Style==0||Style==2||Style==5||Style==6));
     ++Cases;
    }
 assert(Cases==3520);
 for(int Style=0;Style<WeaponStyleCount;++Style){
  FWeaponStyleChoice Choice{};
  Choice.Offer(Style);Choice.Offer(Style);
  assert(Choice.Resolve()==Style);
  Choice.Offer((Style+1)%WeaponStyleCount);assert(Choice.Resolve()==0);
 }
 FWeaponStyleChoice Invalid{};Invalid.Offer(8);assert(Invalid.Conflicted&&Invalid.Resolve()==0);
}
static void TestNativeMagicalWeaponAcquisition(){
 using namespace MoonfallOmniattack;
 unsigned Cases=0;
 for(int Trait=-1;Trait<=4;++Trait)
  for(int Rarity=-1;Rarity<=6;++Rarity)
   for(int Tier=0;Tier<=26;++Tier){
    const int Style=NativeWeaponStyle(Trait,Rarity,Tier);
    if(Trait!=3||Rarity<1||Rarity>5||Tier<1||Tier>25)assert(Style==0);
    else {
     assert(Style==(Rarity==1?4:Rarity==2?5:Rarity==3?6:7));
     assert(Style==NativeWeaponStyle(Trait,Rarity,1));
     assert(Style==NativeWeaponStyle(Trait,Rarity,25));
    }
    ++Cases;
   }
 assert(Cases==1296);
 for(int Level=-1;Level<=101;++Level){
  const int N=MagicalVendorCount(Level);
  assert(N==(Level<1||Level>100?0:Level<10?1:Level<20?2:Level<30?3:4));
  for(int R=1;R<=N;++R)assert(NativeWeaponStyle(3,R,1)==R+3);
 }
}
static void TestRuneSockets(){
 using namespace MoonfallRuneSockets;
 for(int Rarity=-1;Rarity<=6;++Rarity)
  for(int I=-1;I<=3;++I)
   for(Target T:{Target::Weapon,Target::Armor,Target::Invalid})
    for(bool Perk:{false,true}){
     const bool Open=T!=Target::Invalid&&Rarity>=1&&Rarity<=5&&I>=0&&I<=2
       &&(I==0||(I==1&&Rarity>=2)||(I==2&&Rarity>=4));
     const Shape Expected=!Open?Shape::Locked:I==2&&Perk?Shape::Diamond:Shape::Round;
     assert(SocketShape(Rarity,I,T,Perk)==Expected);
     for(int R=0;R<=RuneCount;++R){
      const auto Id=static_cast<Rune>(R);
      const bool Fit=R>0&&R<RuneCount&&Open&&Catalog[R].Form==Expected&&Catalog[R].Gear==T;
      assert(Fits(Rarity,I,T,Perk,Id)==Fit);
     }
    }
 Inventory Bag;
 Loadout First{1},Second{2};
 assert(Bag.Grant(Rune::Might)&&Bag.Grant(Rune::FrostPerk)&&Bag.Grant(Rune::Spellpower));
 assert(Socket(Bag,First,5,Target::Weapon,true,0,Rune::Might));
 assert(!Socket(Bag,Second,5,Target::Weapon,true,0,Rune::Might));
 assert(!Socket(Bag,First,5,Target::Weapon,true,1,Rune::FrostPerk));
 assert(Socket(Bag,First,5,Target::Weapon,true,2,Rune::FrostPerk));
 assert(Socket(Bag,First,5,Target::Weapon,true,0,Rune::Spellpower));
 assert(Bag.Counts[int(Rune::Might)]==1&&First.Sockets[0]==Rune::Spellpower);
 assert(Socket(Bag,Second,5,Target::Weapon,true,0,Rune::Might));
 assert(Unsocket(Bag,First,5,Target::Weapon,true,2));
 assert(Bag.Counts[int(Rune::FrostPerk)]==1);
 assert(!Unsocket(Bag,First,5,Target::Weapon,true,2));
 Bag.Counts[int(Rune::Might)]=MaxOwned;
 assert(!Unsocket(Bag,Second,5,Target::Weapon,true,0));
 assert(Second.Sockets[0]==Rune::Might);
 Loadout Invalid{};
 assert(!Socket(Bag,Invalid,5,Target::Weapon,true,0,Rune::Might));
 assert(!Fits(5,2,Target::Armor,false,Rune::GuardianPerk));
}
static void TestRuneInstanceLedger(){
 using namespace MoonfallRuneSockets;
 Ledger L;
 auto A=L.Add(5,Target::Weapon,true),B=L.Add(5,Target::Weapon,true);
 assert(A&&B&&A!=B&&L.Valid());
 assert(L.Bag.Grant(Rune::Might)&&L.Bag.Grant(Rune::FrostPerk));
 assert(L.InsertRune(A,0,Rune::Might)&&L.InsertRune(A,2,Rune::FrostPerk));
 assert(!L.InsertRune(B,0,Rune::Might)&&L.Find(B)->Item.Sockets[0]==Rune::Empty);
 assert(!L.UpdateQuality(A,2,true)&&L.Find(A)->Rarity==5);
 assert(!L.UpdateQuality(A,5,false)&&L.Find(A)->PerkEligible);
 assert(L.UpdateQuality(B,4,true));
 const Ledger Saved=L;
 Ledger Restored;assert(Restored.Restore(Saved));
 assert(Restored.Find(A)->Item.Sockets[2]==Rune::FrostPerk);
 Ledger Bad=Saved;Bad.Items[1].Item.Instance=A;
 assert(!Restored.Restore(Bad)&&Restored.Valid()&&Restored.Find(B));
 Bad=Saved;Bad.NextId=B;
 assert(!Restored.Restore(Bad)&&Restored.NextId==Saved.NextId);
 Bad=Saved;Bad.Bag.Counts[0]=1;
 assert(!Restored.Restore(Bad));
 L.Bag.Counts[int(Rune::FrostPerk)]=MaxOwned;
 assert(!L.RemoveItem(A)&&L.Find(A)&&L.Bag.Counts[int(Rune::Might)]==0);
 L.Bag.Counts[int(Rune::FrostPerk)]=MaxOwned-1;
 assert(L.RemoveItem(A)&&!L.Find(A)&&L.Find(B));
 assert(L.Bag.Counts[int(Rune::FrostPerk)]==MaxOwned&&L.Bag.Counts[int(Rune::Might)]==1);
 assert(L.InsertRune(B,0,Rune::Might)&&L.RemoveRune(B,0));
 const auto C=L.Add(0,Target::Armor,false);assert(C>B);
 assert(!L.InsertRune(C,0,Rune::Might));
 assert(L.UpdateQuality(C,1,false)&&L.Bag.Grant(Rune::Vitality));
 assert(L.InsertRune(C,0,Rune::Vitality));
 assert(!L.InsertRune(C,0,Rune::Might));
 assert(!L.RemoveItem(A)&&!L.RemoveRune(A,0));
 Ledger Full;
 for(int I=0;I<Ledger::Capacity;++I)assert(Full.Add(0,Target::Weapon,false));
 assert(!Full.Add(0,Target::Weapon,false)&&Full.Valid());
 Ledger Exhausted;Exhausted.NextId=UINT64_MAX;
 assert(!Exhausted.Add(0,Target::Weapon,false));
}
static void TestRuneSaveCodec(){
 using namespace MoonfallRuneSockets;
 Ledger Source;
 const auto A=Source.Add(5,Target::Weapon,true);
 const auto B=Source.Add(4,Target::Armor,false);
 assert(A&&B&&Source.Bag.Grant(Rune::FrostPerk)&&Source.Bag.Grant(Rune::Vitality));
 assert(Source.InsertRune(A,2,Rune::FrostPerk));
 assert(Source.InsertRune(B,2,Rune::Vitality));
 std::vector<uint64_t> Words;
 assert(EncodeLedger(Source,Words)&&Words.size()==SaveHeaderWords+2*SaveItemWords);
 Ledger Restored;
 assert(DecodeLedger(Words,Restored)&&Restored.Valid());
 assert(Restored.NextId==Source.NextId&&Restored.Find(A)->Item.Sockets[2]==Rune::FrostPerk);
 assert(Restored.Find(B)->Item.Sockets[2]==Rune::Vitality);
 std::vector<uint64_t> RoundTrip;
 assert(EncodeLedger(Restored,RoundTrip)&&RoundTrip==Words);
 // Every truncated record fails without modifying the destination.
 for(std::size_t N=0;N<Words.size();++N){
  std::vector<uint64_t> Short(Words.begin(),Words.begin()+N);
  assert(!DecodeLedger(Short,Restored));
  assert(EncodeLedger(Restored,RoundTrip)&&RoundTrip==Words);
 }
 auto Reject=[&](std::size_t Index,uint64_t Value){
  auto Bad=Words;Bad[Index]=Value;
  assert(!DecodeLedger(Bad,Restored));
  assert(EncodeLedger(Restored,RoundTrip)&&RoundTrip==Words);
 };
 Reject(0,SaveVersion+1);Reject(1,0);Reject(2,Ledger::Capacity+1);
 Reject(3,1);Reject(4,MaxOwned+1);
 Reject(SaveHeaderWords,0);
 Reject(SaveHeaderWords+1,6);Reject(SaveHeaderWords+2,2);
 Reject(SaveHeaderWords+3,2);Reject(SaveHeaderWords+6,RuneCount);
 Reject(SaveHeaderWords+6,static_cast<uint64_t>(Rune::Vitality));
 Reject(SaveHeaderWords+SaveItemWords,A);
 auto Trailing=Words;Trailing.push_back(0);assert(!DecodeLedger(Trailing,Restored));
 Ledger Empty;assert(EncodeLedger(Empty,Words)&&DecodeLedger(Words,Restored)&&Restored.Items.empty());
 Ledger Full;
 for(int I=0;I<Ledger::Capacity;++I)assert(Full.Add(0,Target::Weapon,false));
 assert(EncodeLedger(Full,Words)&&Words.size()==MaxSaveWords);
 assert(DecodeLedger(Words,Restored)&&Restored.Items.size()==Ledger::Capacity);
 Ledger High;High.NextId=UINT64_MAX-1;
 assert(High.Add(5,Target::Weapon,true)==UINT64_MAX-1);
 assert(EncodeLedger(High,Words)&&DecodeLedger(Words,Restored)&&Restored.NextId==UINT64_MAX);
 assert(!Restored.Add(5,Target::Weapon,true));
}
static void TestHybridRuneColors(){
 using namespace MoonfallRuneSockets;
 for(int S=0;S<=9;++S)for(int R=0;R<=9;++R){
  const bool Expected=S==8?R==8:(S==1||S==2||S==4)&&R>=1&&R<=7&&(S&R)!=0;
  assert(MatchesColor(static_cast<Color>(S),static_cast<Color>(R))==Expected);
 }
 Ledger L;
 const auto W=L.Add(5,Target::Weapon,true),A=L.Add(5,Target::Armor,false);
 assert(W&&A);
 for(Rune R:{Rune::Jade,Rune::Ember,Rune::FrostPerk,Rune::PrismaticArmor,Rune::VerdantGuard,Rune::VioletGuard})
  assert(L.Bag.Grant(R));
 assert(L.InsertRune(W,0,Rune::Jade)); // Legal mismatch.
 assert(!HasDefaultSocketBonus(L.Find(W)->Item,5,Target::Weapon,true));
 assert(L.InsertRune(W,1,Rune::Ember)&&L.InsertRune(W,2,Rune::FrostPerk));
 assert(!HasDefaultSocketBonus(L.Find(W)->Item,5,Target::Weapon,true));
 assert(L.InsertRune(W,0,Rune::Ember)==false); // Already socketed, not owned.
 assert(L.Bag.Grant(Rune::Amethyst)&&L.InsertRune(W,0,Rune::Amethyst));
 assert(L.Bag.Counts[int(Rune::Jade)]==1);
 assert(HasDefaultSocketBonus(L.Find(W)->Item,5,Target::Weapon,true));
 assert(L.InsertRune(A,0,Rune::PrismaticArmor)&&L.InsertRune(A,1,Rune::VerdantGuard)&&L.InsertRune(A,2,Rune::VioletGuard));
 assert(HasDefaultSocketBonus(L.Find(A)->Item,5,Target::Armor,false));
 ColorCounts C{};
 assert(EquippedColors(L,{W},C)&&C.Red==2&&C.Yellow==1&&C.Blue==1);
 assert(!MetaActive(Rune::FrostPerk,C)&&MetaActive(Rune::FlamePerk,C));
 assert(EquippedColors(L,{W,A},C)&&C.Red==4&&C.Yellow==3&&C.Blue==4);
 assert(MetaActive(Rune::FrostPerk,C)&&MetaActive(Rune::GuardianPerk,C));
 assert(!EquippedColors(L,{W,W},C)&&C.Blue==4);
 assert(!EquippedColors(L,{W,9999},C)&&C.Blue==4);
 assert(!MetaActive(Rune::FrostPerk,{-1,3,3}));
 // Original V1 ledger has eleven rune counts. V2 appends new IDs.
 std::vector<uint64_t> Old={1,2,1,0,1,0,0,0,0,0,0,0,0,0,
    1,5,0,1,0,0,static_cast<uint64_t>(Rune::FrostPerk)};
 Ledger Migrated;
 assert(DecodeLedger(Old,Migrated)&&Migrated.Bag.Counts[int(Rune::Might)]==1);
 assert(Migrated.Find(1)->Item.Sockets[2]==Rune::FrostPerk);
 Old.back()=static_cast<uint64_t>(Rune::PrismaticWeapon);
 assert(!DecodeLedger(Old,Migrated));
 std::vector<uint64_t> Words;assert(EncodeLedger(L,Words));
 assert(DecodeLedger(Words,Migrated)&&Migrated.Bag.Counts[int(Rune::Jade)]==1);
}
static void TestRuneForge(){
 using namespace MoonfallRuneSockets;
 for(int I=1;I<=RuneFamilies;++I){
  const auto Base=static_cast<Rune>(I);
  for(int Q=1;Q<=QualityCount;++Q){
   const auto R=AtQuality(Base,Q);
   assert(ValidRune(R)&&BaseRune(R)==Base&&RuneQuality(R)==Q);
   assert(RuneColor(R)==RuneColor(Base));
   assert(Catalog[int(R)].Form==Catalog[I].Form&&Catalog[int(R)].Gear==Catalog[I].Gear);
   assert(MetaActive(R,{3,3,3})==MetaActive(Base,{3,3,3}));
   const auto Recipe=ForgeRecipe(R);
   assert(Recipe.Valid()&&Recipe.Output==R);
   if(Q>1)assert(Recipe.Input==AtQuality(Base,Q-1)&&Recipe.Copies==3);
   else assert(Recipe.Input==Rune::Empty&&Recipe.Copies==0);
  }
 }
 assert(!ValidRune(AtQuality(Rune::Might,0))&&!ValidRune(AtQuality(Rune::Might,4)));
 Inventory B;ForgeProgress P;int Salvage=10000;
 assert(!ForgeRune(B,P,Salvage,Rune::GreaterMight));
 assert(!ForgeRune(B,P,Salvage,Rune::FlamePerk));
 for(int I=0;I<10;++I)assert(ForgeRune(B,P,Salvage,Rune::Might));
 assert(P.Rank()==3&&B.Counts[int(Rune::Might)]==10&&Salvage==9800);
 assert(ForgeRune(B,P,Salvage,Rune::GreaterMight));
 assert(B.Counts[int(Rune::Might)]==7&&B.Counts[int(Rune::GreaterMight)]==1&&Salvage==9770);
 assert(!ForgeRune(B,P,Salvage,Rune::MasterworkMight));
 P.Crafts=45;B.Counts[int(Rune::GreaterMight)]=3;
 assert(ForgeRune(B,P,Salvage,Rune::MasterworkMight));
 assert(B.Counts[int(Rune::GreaterMight)]==0&&B.Counts[int(Rune::MasterworkMight)]==1);
 const int Before=Salvage,Count=P.Crafts;
 B.Counts[int(Rune::MasterworkMight)]=MaxOwned;
 assert(!ForgeRune(B,P,Salvage,Rune::MasterworkMight)&&Before==Salvage&&Count==P.Crafts);
 int Poor=0;assert(!ForgeRune(B,P,Poor,Rune::Might)&&Poor==0);
 Ledger L;L.Bag=B;
 const auto Id=L.Add(5,Target::Weapon,true);
 assert(L.InsertRune(Id,0,Rune::MasterworkMight));
 std::vector<uint64_t> Words;assert(EncodeLedger(L,Words));
 Ledger Restored;assert(DecodeLedger(Words,Restored));
 assert(Restored.Find(Id)->Item.Sockets[0]==Rune::MasterworkMight);
 // V2 retained all original 18 base rune IDs.
 std::vector<uint64_t> V2(3+V2RuneCount,0);V2[0]=2;V2[1]=1;
 V2[3+int(Rune::PrismaticArmor)]=2;
 assert(DecodeLedger(V2,Restored)&&Restored.Bag.Counts[int(Rune::PrismaticArmor)]==2);
 assert(Restored.Bag.Counts[int(Rune::GreaterMight)]==0);
}
static void TestRuneRewardsAndBonuses(){
 using namespace MoonfallRuneSockets;
 Ledger L;
 const auto W=L.Add(5,Target::Weapon,true),A=L.Add(5,Target::Armor,false);
 for(Rune R:{Rune::MasterworkMight,Rune::GreaterPrecision,Rune::MasterworkFrostPerk,
      Rune::PrismaticArmor,Rune::VerdantGuard,Rune::VioletGuard})assert(L.Bag.Grant(R));
 assert(L.InsertRune(W,0,Rune::MasterworkMight)&&L.InsertRune(W,1,Rune::GreaterPrecision)
     &&L.InsertRune(W,2,Rune::MasterworkFrostPerk));
 assert(L.InsertRune(A,0,Rune::PrismaticArmor)&&L.InsertRune(A,1,Rune::VerdantGuard)
     &&L.InsertRune(A,2,Rune::VioletGuard));
 RuneBonuses B{};
 assert(EvaluateEquippedRunes(L,{W},B)&&B.Strength==6&&B.CritBps==150&&B.FrostBps==0);
 assert(EvaluateEquippedRunes(L,{W,A},B)&&B.FrostBps==300&&B.ActiveMetas==1&&B.MatchedItems==2);
 assert(B.Stamina==5&&B.HasteBps==100&&B.ProtectionBps==45);
 assert(!EvaluateEquippedRunes(L,{W,W},B)&&B.FrostBps==300);
 assert(EvaluateEquippedRunes(L,{},B)&&B.Strength==0&&B.FrostBps==0);
 const auto W2=L.Add(5,Target::Weapon,true);
 assert(L.Bag.Grant(Rune::FrostPerk)&&L.InsertRune(W2,2,Rune::FrostPerk));
 assert(EvaluateEquippedRunes(L,{W,A,W2},B)&&B.ActiveMetas==2&&B.FrostBps==300);
 for(int I=0;I<100;++I)AddRoundBonus(B,Rune::MasterworkMight);
 assert(B.Strength==24);
 for(int S=0;S<4;++S){
  const auto Source=static_cast<DropSource>(S);
  int Drops=0;
  for(int Roll=0;Roll<10000;++Roll)
   if(ValidRune(RollRuneDrop(Source,100,Roll,9999,0)))++Drops;
  assert(Drops==DropChanceBps(Source));
  for(int Level:{1,19,20,29,30,49,50,100})
   for(int Q:{0,499,500,999,1000,1499,1500,3499,3500,9999})
    for(int F=0;F<10000;F+=113){
     const Rune R=RollRuneDrop(Source,Level,0,Q,F);
     assert(ValidRune(R));
     const bool Premium=Source==DropSource::Boss||Source==DropSource::Dungeon;
     if(RuneQuality(R)==3)assert(Premium&&Level>=50);
     if(RuneQuality(R)==2)assert(Level>=20);
     if(RuneColor(R)==Color::Meta)assert(Premium&&Level>=30);
     if(RuneColor(R)==Color::Prismatic)assert((Premium||Source==DropSource::Elite)&&Level>=20);
    }
 }
 assert(RollRuneDrop(DropSource::Boss,0,0,0,0)==Rune::Empty);
 assert(RollRuneDrop(DropSource::Boss,100,0,-1,0)==Rune::Empty);
 assert(RollRuneDrop(static_cast<DropSource>(99),100,0,0,0)==Rune::Empty);
}
int main() {
    TestRuneRewardsAndBonuses();
    TestRuneForge();
    TestHybridRuneColors();
    TestRuneSaveCodec();
    TestRuneSockets();
    TestRuneInstanceLedger();
    // Check every channel and invalid combination, including the total
    // attunement budget when legendary Focus and four-piece bonuses coexist.
    for(int School=-1;School<=6;++School)
     for(int Trait=-1;Trait<=4;++Trait)
      for(int Tier : {0,1,20,25,26})
       for(int Rarity=-1;Rarity<=6;++Rarity){
        const bool Valid=School>=0&&School<6&&Tier>=1&&Tier<=25&&Rarity==5;
        const auto L=MoonfallSpellBook::LegendaryWeaponRune(School,Trait,Tier,Rarity);
        const float P=Valid&&Trait==1&&(School==0||School==4)?0.03f:Valid&&Trait==3&&School==2?0.02f:0.f;
        const float D=Valid&&Trait==3&&(School==0||School==1||School==5)?0.02f:0.f;
        const float S=Valid&&Trait==3&&School==4?0.02f:0.f;
        const float H=Valid&&School==3?(Trait==2?0.04f:Trait==3?0.02f:0.f):0.f;
        assert(std::fabs(L.Primary-1.f-P)<0.00001f);
        assert(std::fabs(L.Periodic-1.f-D)<0.00001f);
        assert(std::fabs(L.Splash-1.f-S)<0.00001f);
        assert(std::fabs(L.Healing-1.f-H)<0.00001f);
        const auto B=MoonfallSpellBook::WeaponAttunement(School,Trait,Tier,Rarity,4);
        const auto T=MoonfallSpellBook::TotalWeaponAttunement(School,Trait,Tier,Rarity,4);
        assert(std::fabs(T.Primary-B.Primary-P)<0.00001f&&T.Primary<=1.08501f);
        assert(std::fabs(T.Periodic-B.Periodic-D)<0.00001f&&T.Periodic<=1.08501f);
        assert(std::fabs(T.Splash-B.Splash-S)<0.00001f&&T.Splash<=1.08501f);
        assert(std::fabs(T.Healing-B.Healing-H)<0.00001f&&T.Healing<=1.08501f);
       }
    for(int Trait=-1;Trait<=4;++Trait){
     const int Expected=Trait<0||Trait>3?-1:Trait==3?1:Trait+1;
     assert(MoonfallSpellBook::NextWeaponRune(Trait)==Expected);
    }
    for(int Start=1;Start<=3;++Start){
     const int Second=MoonfallSpellBook::NextWeaponRune(Start);
     const int Third=MoonfallSpellBook::NextWeaponRune(Second);
     assert(Start!=Second&&Second!=Third&&Third!=Start);
     assert(MoonfallSpellBook::NextWeaponRune(Third)==Start);
    }
    for(int Tier=-1;Tier<=26;++Tier)
     for(int Rarity=-1;Rarity<=6;++Rarity){
      const bool Valid=Tier>=1&&Tier<=25&&Rarity>=2&&Rarity<=5;
      assert(MoonfallSpellBook::ReforgeSalvageCost(Tier,Rarity)==(Valid?12+Tier*2+Rarity*8:0));
     }
    for(int Binding=-1;Binding<=8;++Binding)
     for(int Worn=-1;Worn<=8;++Worn)
      for(bool Valid : {false,true})
       assert(MoonfallSpellBook::MagicalWeaponVisualMatches(Binding,Worn,Valid)
           ==(Valid&&Binding>=4&&Binding<=7&&Binding==Worn));
    for(int School=-1;School<=6;++School)
     for(int Trait=0;Trait<=4;++Trait)
      for(int Tier : {0,1,25,26})
       for(int Rarity=-1;Rarity<=6;++Rarity)
        for(int Pieces : {0,1,2,4,8}){
         const auto A=MoonfallSpellBook::TotalWeaponAttunement(School,Trait,Tier,Rarity,Pieces);
         const float Expected=std::fmax(std::fmax(A.Primary,A.Periodic),std::fmax(A.Splash,A.Healing))-1.f;
         const float Actual=MoonfallSpellBook::AttunementVisualStrength(School,Trait,Tier,Rarity,Pieces);
         assert(std::fabs(Actual-Expected)<0.00001f&&Actual>=0.f&&Actual<=0.08501f);
        }
    // Exhaustive small domain including invalid styles, schools and hands.
    for(int Style=-1;Style<=8;++Style)
     for(int School=-1;School<=6;++School)
      for(int Hand=-1;Hand<=2;++Hand)
       for(bool Dual : {false,true}){
        const bool Valid=Style>=4&&Style<=7&&School>=0&&School<6
           &&Hand>=0&&Hand<=1&&(!Dual||Hand==0);
        const int Expected=Valid?School+(Dual?12:Hand*6):-1;
        assert(MoonfallSpellBook::CastMontageSlot(Style,School,Hand,Dual)==Expected);
       }
    TestCombatBalanceMatrix();
    TestNativeMagicalWeaponAcquisition();
    TestMagicalWeaponMovesets();
    TestMagicalWeaponAttunement();
    TestCriticalSchoolEffects();
    TestSpellbookMasteryDetails();
    TestElementalMasterySpecializations();
    TestRestorationMastery();
    TestElementalSchoolMastery();
    TestRegionalElementalAffinities();
    TestSpecializedReactionEffects();
    TestExpandedReactionDamage();
    TestElementalStatusSnapshot();
    TestFrostFreezeControl();
    TestElementalPeriodicDamage();
    TestArcaneWardDispel();
    TestElementalDebuffs();
    TestEnemySupportWards();
    TestEnemySupportHealing();
    TestEnemySpecializedStrikes();
    TestPackCoordinationRecovery();
    TestSpawnPersonalityDistribution();
    TestEnemyPersonalities();
    TestBossBasicVariety();
    TestBossPhaseTransitions();
    TestElementalReactions();
    TestElementalAffinity();
    TestSpellSplashBalance();
    TestDefensiveEndurance();
    TestCombatResourcePressure();
    TestCombatPackScaling();
    TestMixedCombatEndurance();
    {
        using namespace MoonfallAttributes;
        constexpr auto Start=BuildPrimary(1,0,0,0);
        static_assert(LootTier(1,false,false)==1&&LootTier(1,false,true)==2);
        static_assert(LootTier(60,false,false)==12&&LootTier(60,true,false)==13&&LootTier(60,false,true)==14);
        static_assert(LootTier(100,false,false)==20&&LootTier(100,true,false)==23&&LootTier(100,false,true)==25);
        static_assert(LootTier(0,false,true)==0&&LootTier(101,false,true)==0);
        for(int L=1;L<=100;++L) {
            const int Normal=LootTier(L,false,false), Elite=LootTier(L,true,false), Boss=LootTier(L,false,true);
            assert(Normal>=1&&Elite>=Normal&&Boss>=Elite&&Boss<=25);
            if(L>1) {
                assert(Normal>=LootTier(L-1,false,false));
                assert(Elite>=LootTier(L-1,true,false));
                assert(Boss>=LootTier(L-1,false,true));
            }
            if(L<=60) {
                assert(Normal==Clamp(L/5,1,25));
                assert(Elite==Clamp(L/5+1,1,25));
                assert(Boss==Clamp(L/5+2,1,25));
            }
        }
        static_assert(BossLegendaryChance(60)==12&&BossLegendaryChance(100)==16);
        static_assert(BossEpicOrBetterChance(60)==40&&BossEpicOrBetterChance(100)==48);
        static_assert(EliteLegendaryChance(60)==3&&EliteLegendaryChance(100)==5);
        static_assert(EliteEpicOrBetterChance(60)==12&&EliteEpicOrBetterChance(100)==16);
        static_assert(LootRarityPrecise(100,false,true,1599,0)==5&&LootRarityPrecise(100,false,true,1600,0)==4);
        static_assert(LootRarityPrecise(100,false,true,4799,0)==4&&LootRarityPrecise(100,false,true,4800,0)==3);
        static_assert(LootRarityPrecise(100,true,false,499,0)==5&&LootRarityPrecise(100,true,false,500,0)==4);
        static_assert(LootRarityPrecise(100,true,false,1599,0)==4&&LootRarityPrecise(100,true,false,1600,0)==3);
        for(int L=1;L<=100;++L)for(int R=0;R<10000;++R){
            const int OldBoss=L>=60&&R<1200?5:L>=30&&R<4000?4:3;
            const int OldElite=L>=50&&R<300?5:L>=20&&R<1200?4:R<2700?3:2;
            const int NewBoss=LootRarityPrecise(L,false,true,R,0);
            const int NewElite=LootRarityPrecise(L,true,false,R,0);
            assert(NewBoss>=OldBoss&&NewElite>=OldElite);
            if(L<=60)assert(NewBoss==OldBoss&&NewElite==OldElite);
            if(L>1){
                assert(NewBoss>=LootRarityPrecise(L-1,false,true,R,0));
                assert(NewElite>=LootRarityPrecise(L-1,true,false,R,0));
            }
        }
        static_assert(LootRarityPrecise(60,false,true,1224,25)==5);
        static_assert(LootRarityPrecise(60,false,true,1225,25)==4);
        static_assert(LootRarityPrecise(60,false,false,109,50)==5);
        static_assert(LootRarityPrecise(60,false,false,110,50)<5);
        for(int L=1;L<=100;++L)for(int Rank=0;Rank<3;++Rank)
          for(int R=0;R<10000;++R) {
            const bool Elite=Rank==1,Boss=Rank==2;
            const int Low=LootRarityPrecise(L,Elite,Boss,R,0);
            const int High=LootRarityPrecise(L,Elite,Boss,R,500);
            assert(Low==LootRarity(L,Elite,Boss,R/100,0));
            assert(High==LootRarity(L,Elite,Boss,R/100,500));
            assert(Low<=LootRarityPrecise(L,Elite,Boss,R,50));
            assert(LootRarityPrecise(L,Elite,Boss,R,50)<=High);
            // Expanded ring builds can exceed the old 500-bps soft threshold.
            const int Expanded=LootRarityPrecise(L,Elite,Boss,R,650);
            const int Maximum=LootRarityPrecise(L,Elite,Boss,R,800);
            assert(High<=Expanded&&Expanded<=Maximum&&Maximum<=5);
            assert(Maximum>=(Boss?3:Elite?2:0));
            assert(LootRarityPrecise(L,Elite,Boss,R,801)==Maximum);
            assert(LootRarityPrecise(L,Elite,Boss,R,-1)==Low);
            if(L<(Elite?50:60)&&!Boss)assert(Maximum<5);
            if(Boss&&L<60)assert(Maximum<5);
          }
        static_assert(LootRarity(60,false,true,11,0)==5);
        static_assert(LootRarity(60,false,true,16,500)==5);
        static_assert(LootRarity(60,false,true,17,500)==4);
        static_assert(LootRarity(59,false,true,0,500)==4);
        static_assert(LootRarity(50,true,false,4,500)==5);
        static_assert(LootRarity(60,false,false,1,500)==5);
        for(int L=1;L<=100;++L) {
            for(int Rank=0;Rank<3;++Rank) {
                for(int R=0;R<100;++R) {
                    int Previous=LootRarity(L,Rank==1,Rank==2,R,0);
                    assert(Previous>= (Rank==2?3:Rank==1?2:0));
                    for(int Luck=100;Luck<=500;Luck+=100) {
                        const int Next=LootRarity(L,Rank==1,Rank==2,R,Luck);
                        assert(Next>=Previous && Next<=5);
                        Previous=Next;
                    }
                }
            }
        }
        static_assert(Start.Strength==10&&Start.Agility==10&&Start.Intellect==10&&Start.Stamina==10);
        constexpr auto Gear=BuildPrimary(1,5,3,7);
        static_assert(Gear.Strength==20&&Gear.Agility==18&&Gear.Intellect==24&&Gear.Stamina==13);
        constexpr auto Bad=BuildPrimary(-100,-1,-1,-1);
        static_assert(Bad.Strength==10&&Bad.Stamina==10);
        constexpr auto Max=BuildPrimary(2147483647,2147483647,2147483647,2147483647);
        static_assert(Max.Strength==258&&Max.Stamina==233);
        static_assert(PhysicalBonusBps(-1)==0&&PhysicalBonusBps(999)==2100);
        static_assert(FinesseBonusBps(999)==1050&&SpellBonusBps(999)==2100);
        static_assert(MeleeBonusBps(Start)==120&&MeleeBonusBps(Gear)==232);
        static_assert(MeleeBonusBps(Max)==3000&&MeleeBonusBps({-1,-1,0,0})==0);
        static_assert(PhysicalBonusBps(200)==1600&&FinesseBonusBps(200)==800);
        static_assert(PhysicalBonusBps(250)<2000&&SpellBonusBps(250)<2000);
        static_assert(FinesseBonusBps(250)<1000);
        static_assert(PhysicalBonusBps(258)==2000&&FinesseBonusBps(258)==1000);
        static_assert(SpellBonusBps(258)==2000);
        for(int P=1;P<=258;++P) {
            assert(PhysicalBonusBps(P)>PhysicalBonusBps(P-1));
            assert(FinesseBonusBps(P)>FinesseBonusBps(P-1));
            assert(SpellBonusBps(P)>SpellBonusBps(P-1));
        }
        static_assert(HealthBonus(-1)==0&&HealthBonus(999)==446);
        static_assert(HealthBonus(Start.Stamina)==0);
        static_assert(HealthBonus(Gear.Stamina)==ArmorHealthDelta(0,3));
        static_assert(HealthBonus(Max.Stamina)==LevelHealthGain(99)+ArmorHealthDelta(0,25));
        static_assert(ArmorHealthDelta(25,0)==-50&&ArmorHealthDelta(-1,999)==50);
        static_assert(LevelHealthGain(-1)==0&&LevelHealthGain(999)==396);
        static_assert(SpeedBonusBps(-1)==0&&SpeedBonusBps(0)==0);
        static_assert(SpeedBonusBps(5)==200&&SpeedBonusBps(999)==1000);
        static_assert(LeechBonusBps(-1)==0&&LeechBonusBps(0)==0);
        static_assert(LeechBonusBps(5)==100&&LeechBonusBps(999)==500);
        static_assert(GearSpeedBps(25,5)==1150&&GearSpeedBps(0,5)==0);
        static_assert(GearLeechBps(0,0,25,5)==350);
        static_assert(GearLeechBps(25,5,25,5)==750);
        static_assert(GearLeechBps(0,5,0,5)==0);
        static_assert(LootRarityPrecise(60,false,true,1850,650)==4);
        static_assert(LootRarityPrecise(60,false,true,1849,650)==5);
        constexpr auto ExpandedPrimary=BuildArmorPrimary(Max,25,25,25);
        static_assert(ExpandedPrimary.Strength==283&&ExpandedPrimary.Agility==283&&ExpandedPrimary.Intellect==283);
        static_assert(ExpandedPrimary.Stamina==Max.Stamina&&MeleeBonusBps(ExpandedPrimary)==3150);
        static_assert(GearDelta(3,5,6).Intellect==1&&GearDelta(4,5,6).Strength==1&&GearDelta(6,5,6).Agility==1);
        constexpr auto Weapon=GearDelta(0,2,5);
        static_assert(Weapon.Strength==6&&Weapon.Agility==3);
        constexpr auto Armor=GearDelta(1,5,2);
        static_assert(Armor.Stamina==-3&&Armor.Agility==-3);
        static_assert(GearDelta(2,0,5).Intellect==10);
        static_assert(GearDelta(7,0,25).SpeedBps==1000);
        static_assert(GearDelta(11,25,0).LeechBps==-500);
        static_assert(GearDelta(8,0,25).Strength==0&&GearDelta(8,0,25).SpeedBps==0);
        static_assert(GearDelta(0,5,5).Strength==0);
        static_assert(!SecondaryInDiminishingReturns(0.16f,0.05f,0.25f));
        static_assert(SecondaryInDiminishingReturns(0.18f,0.05f,0.25f));
        static_assert(SecondaryInDiminishingReturns(0.5f,0.f,0.2f));
        static_assert(!SecondaryInDiminishingReturns(0.5f,0.2f,0.1f));
        float AboveOldHasteWait=0.f;
        assert(MoonfallSpellBook::TryCooldownRemaining(1.f,0.f,0.f,0.5f,AboveOldHasteWait));
        assert(AboveOldHasteWait>0.666f&&AboveOldHasteWait<0.667f);
        assert(!MoonfallSpellBook::TryCooldownRemaining(1.f,0.f,0.f,1.01f,AboveOldHasteWait));
        constexpr auto Open=SetBuildProfile(0,0,0);
        static_assert(Open.ActiveFamilies==0&&Open.NextTrait==0&&Open.PiecesNeeded==0);
        constexpr auto ForceBuild=SetBuildProfile(3,0,0);
        static_assert(ForceBuild.ActiveFamilies==1&&ForceBuild.NextTrait==1&&ForceBuild.PiecesNeeded==1);
        constexpr auto Mixed=SetBuildProfile(4,2,0);
        static_assert(Mixed.ActiveFamilies==2&&Mixed.CompleteFamilies==1&&Mixed.NextTrait==2);
        constexpr auto Tie=SetBuildProfile(1,3,0);
        static_assert(Tie.NextTrait==0&&Tie.PiecesNeeded==1);
        constexpr auto Complete=SetBuildProfile(4,4,4);
        static_assert(Complete.CompleteFamilies==3&&Complete.PiecesNeeded==0);
        static_assert(SetBuildProfile(-1,0,999).CompleteFamilies==1);
        static_assert(MightSpellBonus(-1)==0.f&&MightSpellBonus(0)==0.f);
        static_assert(MightSpellBonus(1000)==0.10f&&InsightManaBonus(1000)==0.20f&&ResolveStaminaBonus(1000)==0.30f);
        for(int Points=-10;Points<=250;++Points){
            const float M=Points*0.001f,I=Points*0.002f,R=Points*0.003f;
            assert(MightSpellBonus(Points)==(M<0.f?0.f:M>0.10f?0.10f:M));
            assert(InsightManaBonus(Points)==(I<0.f?0.f:I>0.20f?0.20f:I));
            assert(ResolveStaminaBonus(Points)==(R<0.f?0.f:R>0.30f?0.30f:R));
        }
        static_assert(TwoPieceSetBonus(1,1)==0.f&&TwoPieceSetBonus(1,2)==0.03f);
        static_assert(TwoPieceSetBonus(2,2)==0.03f&&TwoPieceSetBonus(3,2)==0.04f);
        static_assert(ThreePieceSetBonus(1,2)==0.f&&ThreePieceSetBonus(1,3)==0.04f);
        static_assert(ThreePieceSetBonus(2,3)==0.025f&&ThreePieceSetBonus(3,3)==0.06f);
        for(int Trait=0;Trait<=4;++Trait)for(int Pieces=-1;Pieces<=25;++Pieces){
            assert(TwoPieceSetBonus(Trait,Pieces)==(Pieces<2?0.f:Trait==1||Trait==2?0.03f:Trait==3?0.04f:0.f));
            assert(ThreePieceSetBonus(Trait,Pieces)==(Pieces<3?0.f:Trait==1?0.04f:Trait==2?0.025f:Trait==3?0.06f:0.f));
        }
        static_assert(FourPieceSetBps(1,3)==0&&FourPieceSetBps(1,4)==200);
        static_assert(FourPieceSetBps(2,4)==150&&FourPieceSetBps(3,4)==200);
        static_assert(FourPieceSetBps(0,4)==0&&FourPieceSetBps(4,24)==0);
        static_assert(FourPieceSetBps(1,24)==FourPieceSetBps(1,4));
        // All nine raw set milestones and every legal old/new piece count.
        constexpr int Expected[3][3]={{300,400,200},{300,250,150},{400,600,200}};
        for(int Trait=1;Trait<=3;++Trait)for(int Threshold=2;Threshold<=4;++Threshold){
            const int Bonus=Expected[Trait-1][Threshold-2];
            assert(SetMilestoneBps(Trait,Threshold)==Bonus);
            for(int Before=0;Before<=24;++Before)for(int After=0;After<=24;++After){
                const int Delta=((After>=Threshold?1:0)-(Before>=Threshold?1:0))*Bonus;
                assert(SetMilestoneDeltaBps(Trait,Threshold,Before,After)==Delta);
                assert(SetMilestoneDeltaBps(Trait,Threshold,Before,After)==-SetMilestoneDeltaBps(Trait,Threshold,After,Before));
            }
        }
        static_assert(SetMilestoneBps(0,2)==0&&SetMilestoneBps(4,4)==0);
        static_assert(SetMilestoneDeltaBps(1,2,-1,2)==0&&SetMilestoneDeltaBps(2,3,2,25)==0);

        static_assert(LegendaryAffixBps(-1)==0&&LegendaryAffixBps(0)==0);
        static_assert(LegendaryAffixBps(1)==50&&LegendaryAffixBps(2)==100);
        static_assert(LegendaryAffixBps(3)==150&&LegendaryAffixBps(24)==350);
        static_assert(ExtraAffixBps(999)+LegendaryAffixBps(24)==725);
        static_assert(ExtraAffixBps(-1)==0&&ExtraAffixBps(0)==0);
        static_assert(ExtraAffixBps(5)==50&&ExtraAffixBps(20)==200&&ExtraAffixBps(999)==375);
        for(int I=1;I<=20;++I)assert(ExtraAffixBps(I)-ExtraAffixBps(I-1)==10);
        MoonfallEquipmentLayout::FFullLoadout SingleRing{};
        SingleRing[8]=MoonfallEquipmentLayout::EncodeFullItem(8,1,5,25);
        const auto SingleBonus=MoonfallEquipmentLayout::BuildRingBonusesValidated(SingleRing,9);
        assert(SingleBonus.Valid&&SingleBonus.EquippedCount==1&&SingleBonus.CritBps==125&&SingleBonus.MasteryBps==37);
        static_assert(MeleeHasteRate(-1.f)==1.f&&MeleeHasteRate(0.f)==1.f);
        static_assert(MeleeHasteRate(1.f)==2.f&&MeleeHasteRate(2.f)==2.f);
        static_assert(CriticalMultiplier(false,true)==1.f&&CriticalMultiplier(true,false)==1.5f);
        static_assert(CriticalMultiplier(true,true)==1.65f);
        static_assert(WeaponForceSpellBonus(false)==0.f&&WeaponForceSpellBonus(true)==0.06f);
        static_assert(AccessoryFocusManaBonus(false)==0.f&&AccessoryFocusManaBonus(true)==0.08f);
        for(int N=-1;N<=30;++N){
            const float WT=0.018f*N,WR=N*0.015f,AT=N*0.012f,AR=N*0.02f;
            const float OldWeapon=WT<0.f?0.f:WT>0.35f?0.35f:WT;
            const float ExpectedWeapon=OldWeapon+0.009f*Clamp(Clamp(N,0,25)-20,0,5);
            assert(WeaponTierSpellBonus(N)==ExpectedWeapon);
            if(N<=20)assert(WeaponTierSpellBonus(N)==OldWeapon);
            if(N>0&&N<=25)assert(WeaponTierSpellBonus(N)>WeaponTierSpellBonus(N-1));
            assert(WeaponRaritySpellBonus(N)==(WR<0.f?0.f:WR>0.075f?0.075f:WR));
            const float OldAccessory=AT<0.f?0.f:AT>0.25f?0.25f:AT;
            const float ExpectedAccessory=OldAccessory+0.006f*Clamp(Clamp(N,0,25)-21,0,4);
            assert(AccessoryTierManaBonus(N)==ExpectedAccessory);
            if(N<=21)assert(AccessoryTierManaBonus(N)==OldAccessory);
            if(N>0&&N<=25)assert(AccessoryTierManaBonus(N)>AccessoryTierManaBonus(N-1));
            assert(AccessoryRarityManaBonus(N)==(AR<0.f?0.f:AR>0.10f?0.10f:AR));
        }
        static_assert(WeaponTierSpellBonus(25)>0.3949f&&WeaponTierSpellBonus(25)<0.3951f);
        static_assert(AccessoryTierManaBonus(25)>0.2739f&&AccessoryTierManaBonus(25)<0.2741f);
        static_assert(WeaponTierSpellBonus(999)==WeaponTierSpellBonus(25));
        static_assert(AccessoryTierManaBonus(999)==AccessoryTierManaBonus(25));
        static_assert(EquipmentArmorCeiling==0.34f);
        static_assert(LegendaryArmorBonus(false)==0.f&&LegendaryArmorBonus(true)==0.015f);
        static_assert(LegendaryHasteBonus(false)==0.f&&LegendaryHasteBonus(true)==0.025f);
        static_assert(GearMasteryRating(-1)==0.f&&GearMasteryRating(0)==0.f);
        static_assert(GearMasteryRating(80)>0.11999f&&GearMasteryRating(80)<0.12001f);
        static_assert(GearMasteryRating(250)>0.13999f&&GearMasteryRating(250)<0.14001f);
        static_assert(GearMasteryRating(2147483647)==GearMasteryRating(600));
        for(int I=1;I<=600;++I)assert(GearMasteryRating(I)>GearMasteryRating(I-1));
        for(int P=259;P<=283;++P){assert(PhysicalBonusBps(P)>PhysicalBonusBps(P-1));assert(FinesseBonusBps(P)>FinesseBonusBps(P-1));}
        static_assert(MeleeHitDamage(-1.f)==0.f&&MeleeHitDamage(0.f)==0.f);
        static_assert(MeleeHitDamage(0.5f)==1.f&&MeleeHitDamage(250.f)==250.f);
        static_assert(MeleeHitDamage(251.f)==250.5f&&MeleeHitDamage(350.f)==300.f);
        static_assert(MeleeHitDamage(550.f)==400.f&&MeleeHitDamage(99999.f)==400.f);
        for(int D=2;D<=1000;++D) {
            assert(MeleeHitDamage(float(D))>=MeleeHitDamage(float(D-1)));
            assert(MeleeHitDamage(float(D))<=400.f&&MeleeHitDamage(float(D))<=float(D));
        }
        static_assert(SpellHitDamage(0.f,1.f)==0.f&&SpellHitDamage(100.f,0.f)==0.f);
        static_assert(SpellHitDamage(100.f,3.f)==0.f&&SpellHitDamage(400.f,1.f)==400.f);
        static_assert(SpellHitDamage(500.f,1.f)==450.f&&SpellHitDamage(900.f,1.f)==650.f);
        static_assert(SpellHitDamage(1000.f,2.f)==900.f&&SpellHitDamage(1800.f,2.f)==1300.f);
        for(int D=1;D<=2000;++D) {
            assert(SpellHitDamage(float(D),1.f)>=SpellHitDamage(float(D-1),1.f));
            assert(SpellHitDamage(float(D),1.f)<=650.f&&SpellHitDamage(float(D),1.f)<=float(D));
            assert(SpellHitDamage(float(D*2),2.f)==2.f*SpellHitDamage(float(D),1.f));
        }
        static_assert(LevelSpellPowerMultiplier(1)==1.f);
        static_assert(LevelSpellPowerMultiplier(0)==LevelSpellPowerMultiplier(1));
        static_assert(LevelSpellPowerMultiplier(31)==1.75f);
        static_assert(LevelSpellPowerMultiplier(100)==LevelSpellPowerMultiplier(999));
        for(int L=1;L<=100;++L){
            const float Original=1.f+0.025f*(L-1<30?L-1:30)+0.012f*(L>31?L-31:0);
            assert(LevelSpellPowerMultiplier(L)==Original);
            if(L>1)assert(LevelSpellPowerMultiplier(L)>LevelSpellPowerMultiplier(L-1));
        }
        static_assert(MeleeLevelBonusBps(1)==0&&MeleeLevelBonusBps(0)==0);
        static_assert(MeleeLevelBonusBps(31)==3000&&MeleeLevelBonusBps(32)==3070);
        static_assert(MeleeLevelBonusBps(100)==7830&&MeleeLevelBonusBps(999)==7830);
        static_assert(SecondaryRating(0.f,0.05f,0.25f)==0.05f);
        static_assert(SecondaryRating(0.05f,0.05f,0.25f)==0.05f);
        static_assert(SecondaryRating(0.1f,0.f,0.2f)==0.1f);
        static_assert(SecondaryRating(0.2f,0.f,0.2f)<0.2f);
        static_assert(SecondaryRating(1.f,0.f,0.2f)>0.7f);
        static_assert(SecondaryRating(-1.f,0.f,0.2f)==0.f);
        for(int I=1;I<=1000;++I) {
            const float Raw=I*0.001f;
            const float Effective=SecondaryRating(Raw,0.f,0.2f);
            assert(Effective>=SecondaryRating((I-1)*0.001f,0.f,0.2f));
            assert(Effective<=Raw+0.000001f);
            if(I>1)assert(Effective>SecondaryRating((I-1)*0.001f,0.f,0.2f));
        }
        static_assert(EnemyHealthScaleBps(1,false)==10000&&EnemyHealthScaleBps(1,true)==10000);
        static_assert(EnemyHealthScaleBps(31,false)==17500&&EnemyHealthScaleBps(31,true)==20500);
        static_assert(EnemyHealthScaleBps(100,false)==20950&&EnemyHealthScaleBps(100,true)==32920);
        static_assert(EnemyHealthScaleBps(32,false)==17550&&EnemyHealthScaleBps(32,true)==20680);
        static_assert(EnemyDamageScaleBps(1)==10000&&EnemyDamageScaleBps(100)==17740);
        static_assert(EnemyHealthScaleBps(-1,false)==10000&&EnemyHealthScaleBps(999,true)==32920);
        for(int L=2;L<=100;++L) {
            assert(EnemyHealthScaleBps(L,false)-EnemyHealthScaleBps(L-1,false)==(L<=31?250:50));
            assert(EnemyHealthScaleBps(L,true)-EnemyHealthScaleBps(L-1,true)==(L<=31?350:180));
            assert(EnemyHealthScaleBps(L,false)<=EnemyHealthScaleBps(L,true));
            assert(EnemyDamageScaleBps(L)>EnemyDamageScaleBps(L-1));
            const int Step=MeleeLevelBonusBps(L)-MeleeLevelBonusBps(L-1);
            assert(Step==(L<=31?100:70));
            const int Early=Clamp(L-1,0,30),Late=Clamp(L-31,0,69);
            const int OldNormal=10000+300*Early+100*Late;
            const int OldMelee=10000+80*Early+40*Late;
            const int NewMelee=10000+MeleeLevelBonusBps(L);
            const int NewNormal=EnemyHealthScaleBps(L,false);
            // Compare level-only damage / HP ratios without float rounding.
            assert(1LL*NewMelee*OldNormal>1LL*OldMelee*NewNormal);
            assert(NewNormal<OldNormal);
            const int PreviousNormal=10000+250*Early+75*Late;
            assert(NewNormal==10000+250*Early+50*Late);
            assert(NewNormal==PreviousNormal-25*Late);
            assert(L<=31?NewNormal==PreviousNormal:NewNormal<PreviousNormal);
            assert(100LL*NewNormal>=92LL*PreviousNormal); // under 8% routine HP reduction
            assert(NewMelee>OldMelee);
            assert(EnemyHealthScaleBps(L,true)==10000+350*Early+180*Late);
            assert(EnemyDamageScaleBps(L)==10000+120*Early+60*Late);
        }
    }
    using namespace MoonfallIslandQuest;
    FJournal J;
    assert(J.Talk(-1,99)==0);
    assert(J.Talk(3,99)==0);
    for (int i=0;i<3;++i) {
        assert(J.State(i)==0);
        assert(J.Talk(i,0)==1);
        assert(J.State(i)==1);
        assert(J.Talk(i,Required(i)-1)==1);
        assert(J.Talk(i,Required(i))==2);
        assert(J.State(i)==2);
        assert(J.Talk(i,Required(i))==3);
        assert(J.Count()==i+1);
    }
    FJournal Early;
    assert(Early.Talk(2,6)==1);
    assert(Early.Count()==0);
    assert(Early.Talk(2,6)==2);
    assert(Early.Count()==1);
    assert(J.Reputation()==90);
    assert(J.Credits==6);
    assert(J.TonicPrice()==1);
    assert(Early.Reputation()==30 && Early.Credits==2);
    assert(Early.TonicPrice()==2);
    int Stock=3;
    assert(!Early.BuyTonic(Stock) && Early.Credits==2);
    Stock=0;
    assert(Early.BuyTonic(Stock) && Stock==1 && Early.Credits==0);
    assert(!Early.BuyTonic(Stock));
    assert(Early.Talk(2,6)==3 && Early.Credits==0);
    Stock=2;
    assert(J.BuyTonic(Stock) && Stock==3 && J.Credits==5);
    assert(!J.BuyTonic(Stock) && J.Credits==5);
    Stock=-1;
    assert(!J.BuyTonic(Stock) && J.Credits==5);
    using namespace MoonfallAquaticRewards;
    for (int index=0;index<6;++index) {
        int high=0;
        for (int roll=0;roll<100;++roll) {
            const int code=RewardCode(index,roll);
            const auto item=MoonfallEquipmentLayout::DecodeFullItem(code);
            assert(MoonfallEquipmentLayout::ValidFullItem(code,RewardSlot(index)));
            assert(item.Trait==3 && item.Tier==index+1);
            if(item.Rarity==(index==5?5:index>=3?4:3)) ++high;
        }
        assert(high==(index==5?20:index>=3?15:20));
    }
    FSessionGear Gear;
    assert(!Gear.Claim(-1,0));
    assert(!Gear.Claim(0,100));
    for(int index=0;index<6;++index) {
        assert(Gear.Claim(index,0));
        assert(!Gear.Claim(index,99));
    }
    assert(Gear.Count()==6 && Gear.Pieces()==3 && Gear.TonicCharges==3);
    assert(Gear.Rarity(0)==4 && Gear.Rarity(1)==4 && Gear.Rarity(2)==5);
    assert(Gear.ConsumeTonic() && Gear.ConsumeTonic() && Gear.ConsumeTonic());
    assert(!Gear.ConsumeTonic());
    using namespace MoonfallAquaticTactics;
    for (int id=0;id<6;++id) {
        const auto B=Behavior(id);
        assert(B.PatrolRadius>0.f && B.PatrolRadius<=105.f);
        assert(B.PatrolRate>0.f && B.PatrolRate<=0.85f);
        assert(B.RecoveryDistance>=0.f && B.RecoveryDistance<=85.f);
        assert(B.StrafeDistance>=0.f && B.StrafeDistance<=85.f);
        assert(B.RecoverySpeedScale>=0.f && B.RecoverySpeedScale<=0.7f);
    }
    assert(Behavior(1).RecoverySpeedScale==0.f);
    assert(Behavior(5).RecoverySpeedScale==0.f);
    assert(Behavior(2).StrafeDistance>Behavior(3).StrafeDistance);
    assert(Behavior(3).RecoveryDistance>Behavior(2).RecoveryDistance);
    assert(Behavior(-1).PatrolRadius==Behavior(0).PatrolRadius);
    for(int Radius=0;Radius<=300;Radius+=5)
        for(int Depth=-100;Depth<=100;Depth+=5)
            for(int Margin:{0,5,10}){
                const double Sq=double(Radius)*Radius+double(Depth)*Depth;
                const bool Expected=Sq<=double(270+Margin)*(270+Margin)&&std::abs(Depth)<=55+Margin;
                assert(WithinHome(Sq,Depth,Margin)==Expected);
            }
    for(int Reach=50;Reach<=350;Reach+=5)
        for(int Offset=-2;Offset<=2;++Offset)
            for(int Now=0;Now<=10;++Now){
                const double Distance=Reach-20+Offset;
                assert(MayCommitAttack(Distance*Distance,float(Reach),Now,5.0)==(Offset<=0&&Now>=5));
            }
    for(int Sequence=-2;Sequence<=8;++Sequence)
        assert(AfterResolvedAttack(Sequence)==(Sequence>=0&&Sequence<6?(Sequence+1)%6:0));
    assert(!MayCommitAttack(-1.0,160.f,10.0,10.0));
    assert(!MayCommitAttack(0.0,160.f,std::numeric_limits<double>::quiet_NaN(),0.0));
    assert(!MayCommitAttack(0.0,160.f,10.0,std::numeric_limits<double>::infinity()));
    assert(!WithinHome(0.0,std::numeric_limits<double>::quiet_NaN()));
    assert(!WithinHome(0.0,0.0,-1.0));
    assert(!WithinHome(0.0,0.0,11.0));
    assert(MayPatrol(true,false,false,850.f));
    assert(!MayPatrol(true,false,false,851.f));
    assert(!MayPatrol(false,false,false,500.f));
    assert(!MayPatrol(true,true,false,500.f));
    assert(!MayPatrol(true,false,true,500.f));
    assert(!MayPatrol(true,false,false,-1.f));
    assert(!MayPatrol(true,false,false,std::numeric_limits<float>::quiet_NaN()));
    for(int Now=0;Now<=20;++Now)
        for(int Attack=-1;Attack<=20;++Attack)
            for(int Recovery=-1;Recovery<=20;++Recovery){
                const bool Expected=Attack==Recovery&&Now<Recovery;
                assert(ResolvedRecovery(Now,Attack,Recovery)==Expected);
                assert(MayReposition(true,ResolvedRecovery(Now,Attack,Recovery),false)==Expected);
            }
    assert(!ResolvedRecovery(std::numeric_limits<double>::quiet_NaN(),12.0,12.0));
    assert(!ResolvedRecovery(0.0,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::infinity()));
    assert(!ResolvedRecovery(-1.0,12.0,12.0));
    for(int Now=0;Now<=10;++Now)
        for(int Attack=0;Attack<=12;++Attack)
            for(int Recovery=-1;Recovery<=12;++Recovery)
                for(int Minimum=Now;Minimum<=13;++Minimum)
                    for(bool Broken:{false,true}){
                        const bool Expected=!Broken&&Attack==Recovery&&Now<Recovery&&Minimum<=Recovery;
                        assert(PreserveRecoveryDuringFlinch(Now,Attack,Recovery,Minimum,Broken)==Expected);
                    }
    assert(!PreserveRecoveryDuringFlinch(10,12,12,std::numeric_limits<double>::quiet_NaN(),false));
    for(int Seen=-1;Seen<=20;++Seen)
        for(int Tick=0;Tick<=100;++Tick)
            for(bool Engaged:{false,true})
                for(bool Clear:{false,true}){
                    const double Now=Tick*0.25;
                    assert(MayInvestigate(Engaged,Clear,Now,Seen)==
                        (Engaged&&!Clear&&Seen>=0&&Now>=Seen&&Now-Seen<1.5));
                }
    assert(!MayInvestigate(true,false,std::numeric_limits<double>::infinity(),0.0));
    assert(!MayInvestigate(true,false,1.0,std::numeric_limits<double>::quiet_NaN()));
    for(int Length=0;Length<=30;++Length)
        for(int Time=-1;Time<=21;++Time)
            for(bool Blocked:{false,true})
                for(bool Penetrating:{false,true}){
                    const double T=Time/20.0;
                    const double Expected=Blocked&&!Penetrating&&Length>0&&T>=0&&T<1?Length*(1-T):0.0;
                    assert(std::abs(SlideBudget(Length,T,Blocked,Penetrating)-Expected)<1e-9);
                }
    assert(SlideBudget(20.0,std::numeric_limits<double>::quiet_NaN(),true,false)==0.0);
    for(int Length=1;Length<=30;++Length)
        for(int Hit=0;Hit<=20;++Hit)
            for(int Travel=0;Travel<=35;++Travel){
                const double Budget=MeasuredSlideBudget(Length,Hit/20.0,Travel,true,false);
                const double Remaining=Length>Travel?Length-Travel:0;
                const double FromHit=Length*(1-Hit/20.0);
                assert(std::abs(Budget-(Remaining<FromHit?Remaining:FromHit))<1e-9);
            }
    for(int BeforeR=250;BeforeR<=300;BeforeR+=10)
        for(int AfterR=250;AfterR<=300;AfterR+=10)
            for(int BeforeZ=45;BeforeZ<=75;BeforeZ+=5)
                for(int AfterZ=45;AfterZ<=75;AfterZ+=5){
                    const int BR=BeforeR>270?BeforeR-270:0,AR=AfterR>270?AfterR-270:0;
                    const int BZ=BeforeZ>55?BeforeZ-55:0,AZ=AfterZ>55?AfterZ-55:0;
                    const bool Expected=(AR==0&&AZ==0)||(AR<=BR&&AZ<=BZ&&(AR<BR||AZ<BZ));
                    assert(MaySlideWithinHome(BeforeR*BeforeR,BeforeZ,AfterR*AfterR,AfterZ)==Expected);
                }
    {
        const double NaN=std::numeric_limits<double>::quiet_NaN();
        const double Inf=std::numeric_limits<double>::infinity();
        for(double Bad:{NaN,Inf,-Inf,-1.0}){
            assert(!MaySlideWithinHome(Bad,0.0,0.0,0.0));
            assert(!MaySlideWithinHome(0.0,0.0,Bad,0.0));
        }
        for(double Bad:{NaN,Inf,-Inf}){
            assert(!MaySlideWithinHome(0.0,Bad,0.0,0.0));
            assert(!MaySlideWithinHome(0.0,0.0,0.0,Bad));
        }
        assert(MaySlideWithinHome(300.0*300.0,70.0,0.0,0.0));
    }
    assert(MayReposition(true,true,false));
    assert(!MayReposition(false,true,false));
    assert(!MayReposition(true,false,false));
    assert(!MayReposition(true,true,true));
    using namespace MoonfallOceanEvents;
    for(int second=0;second<180;++second) assert(Activity(second)==second/60);
    assert(Activity(-1)==0 && Activity(180)==0);
    for(int id=0;id<6;++id) {
        assert(PatrolScale(0,id)==1.f);
        assert(PatrolScale(1,id)>=1.f && PatrolScale(1,id)<=1.45f);
        assert(AwarenessRadius(2,id)<=540.f);
    }
    assert(PatrolScale(1,5)==1.f && PatrolScale(1,1)==1.f);
    assert(AwarenessRadius(2,5)==480.f);
    FSightings Sightings;
    assert(!Sightings.Discover(-1) && !Sightings.Discover(6));
    for(int id=0;id<6;++id) {
        assert(Sightings.Discover(id));
        assert(Sightings.Has(id));
        assert(!Sightings.Discover(id));
        assert(Sightings.Count()==id+1);
    }
    using namespace MoonfallOceanGathering;
    for(int event=0;event<3;++event) {
        FCollection Collection;
        for(int id=0;id<BaseNodeCount;++id) {
            assert(CanCollect(id,true,false,true));
            assert(!CanCollect(id,true,false,false));
            assert(!CanCollect(id,false,true,true));
            assert(Collection.Collect(id,event,0));
            assert(!Collection.Collect(id,event,0));
            assert(MaterialType(id)==id%4);
        }
        assert(Collection.Materials()==12);
        for(int type=0;type<4;++type) assert(Collection.Material(type)==3);
        assert(!Collection.Collect(NodeCount,event,0));
        assert(!Collection.Collect(-1,event,0));
        for(int roll : {0,50,80}) assert(Collection.Catch(event,roll));
        assert(Collection.Catches()==3);
        assert(Collection.Species(0)==1 && Collection.Species(1)==1 && Collection.Species(2)==1);
        for(int i=3;i<100;++i) assert(Collection.Catch(event,0));
        assert(Collection.Catches()==100 && Collection.CanCatch());
        FCollection Limit;
        Limit.Fish[0]=MaxSessionCatches-1;
        assert(Limit.Catch(event,0));
        assert(Limit.Catches()==MaxSessionCatches && !Limit.Catch(event,0));
    }
    FCollection Invalid;
    assert(!Invalid.Collect(4,3,0) && Invalid.Catches()==0);
    // Invalid trophy records cannot advance fishing or fabricate legendary discoveries.
    {
        FCollection Log{};
        assert(Log.Catch(0,0,0,true,0)&&Log.ValidTrophies());
        for(int Bad:{-1,2,std::numeric_limits<int>::max()}){
            auto Broken=Log;
            Broken.TrophySpecies[0]=Bad;
            assert(!Broken.ValidTrophies()&&!Broken.CanCatch()&&!Broken.Catch(0,0,0,true));
            assert(Broken.Fish[0]==1&&Broken.TrophySpecies[0]==Bad);
        }
        auto Broken=Log;
        Broken.TrophyCatches=std::numeric_limits<int>::max();
        assert(!Broken.CanCatch()&&!Broken.Catch(0,0));
        Broken=Log;Broken.LegendarySeen|=8u;
        assert(!Broken.CanCatch()&&!Broken.Catch(0,0));
        Broken=Log;Broken.TrophySpecies[0]=0;Broken.TrophyCatches=0;
        assert(!Broken.CanCatch()&&!Broken.Catch(0,0));
        assert(Log.Catch(0,0,0,false,0)&&Log.ValidTrophies());
        assert(Log.Catches()==2&&Log.TrophyCatches==1&&!Log.LastLegendary);
    }
    // Invalid collection state never overflows counters or awards resources.
    for(int Bad:{std::numeric_limits<int>::min(),-1,std::numeric_limits<int>::max()}){
        FCollection Corrupt{};
        Corrupt.Harvested[1]=Bad;
        assert(Corrupt.Materials()==-1&&!Corrupt.Collect(0,0,0));
        assert(Corrupt.Harvested[0]==0&&Corrupt.ReadyAt[0]==0);
        Corrupt.Fish[1]=Bad;
        assert(Corrupt.Catches()==-1&&!Corrupt.CanCatch()&&!Corrupt.Catch(0,0));
        MoonfallOceanCrafting::FWorkshop Ledger{};
        assert(Ledger.RemainingFish(Corrupt)==-1&&Ledger.FirstAvailableFish(Corrupt)==-1);
    }
    {
        FCollection Corrupt{};
        Corrupt.Fish[0]=MaxSessionCatches;
        Corrupt.Fish[1]=1;
        assert(Corrupt.Catches()==-1&&!Corrupt.CanCatch());
        for(double Bad:{std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity(),-std::numeric_limits<double>::infinity()}){
            Corrupt.ReadyAt[0]=Bad;
            assert(!Corrupt.Ready(0,10)&&!Corrupt.Collect(0,0,10));
            assert(Corrupt.RemainingCooldown(0,10)==-1);
        }
    }
    // The restore timer distinguishes ready, cooling and invalid nodes.
    {
        FCollection Nodes{};
        assert(Nodes.RemainingCooldown(0,0)==0);
        assert(Nodes.RemainingCooldown(-1,0)<0);
        assert(Nodes.RemainingCooldown(0,-1)<0);
        assert(Nodes.Collect(0,0,10,36,true,36,true,true));
        assert(Nodes.RemainingCooldown(0,10)==30);
        assert(Nodes.RemainingCooldown(0,39.999)>0);
        assert(Nodes.RemainingCooldown(0,40)==0);
        Nodes.ReadyAt[0]=-1;
        assert(Nodes.RemainingCooldown(0,40)<0);
        Nodes.ReadyAt[0]=0;
        Nodes.Harvested[0]=MaxMaterialPerType;
        assert(Nodes.RemainingCooldown(0,40)<0);
        Nodes.Harvested[0]=0;
        Nodes.Harvested[1]=-1;
        assert(Nodes.RemainingCooldown(0,40)<0);
        // At 2^58 the 90s guard advances, but the 30s mastered
        // interval rounds to the same double and must not award a harvest.
        FCollection HugeClock{};
        const double Huge=std::ldexp(1.0,58);
        assert(HugeClock.Ready(0,Huge));
        assert(!HugeClock.Collect(0,0,Huge,36,true,36,true,true));
        assert(HugeClock.Materials()==0&&HugeClock.ReadyAt[0]==0);
    }
    assert(!CanCollect(4,false,false,true));
    assert(!Invalid.Catch(3,0) && !Invalid.Catch(0,100));
    // Workshop readiness must match consumption eligibility.
    {
        using namespace MoonfallOceanCrafting;
        using P=ProvisionReadiness;
        assert(CanEatProvision(1,50.f,100.f,false)==P::Ready);
        assert(CanEatProvision(0,50.f,100.f,false)==P::Empty);
        assert(CanEatProvision(1,100.f,100.f,false)==P::FullHealth);
        assert(CanEatProvision(1,50.f,100.f,true)==P::Combat);
        assert(CanEatProvision(-1,50.f,100.f,false)==P::Invalid);
        assert(CanEatProvision(ProvisionCapacity+1,50.f,100.f,false)==P::Invalid);
        assert(CanEatProvision(1,0.f,100.f,false)==P::Invalid);
        assert(CanEatProvision(1,101.f,100.f,false)==P::Invalid);
        assert(CanEatProvision(1,std::numeric_limits<float>::quiet_NaN(),100.f,false)==P::Invalid);
    }
    MoonfallOceanCrafting::FWorkshop Workshop;
    MoonfallOceanGathering::FCollection Supplies;
    MoonfallAquaticRewards::FSessionGear Loan;
    assert(!Workshop.Craft(-1,Supplies,Loan));
    assert(!Workshop.Craft(3,Supplies,Loan));
    assert(!Workshop.Craft(0,Supplies,Loan));
    for(int id=0;id<4;++id) assert(Supplies.Collect(id,0,0));
    for(int roll : {0,50,80}) assert(Supplies.Catch(0,roll));
    assert(Workshop.AvailableMaterials(Supplies)==4);
    assert(Workshop.RemainingFish(Supplies)==3);
    Loan.TonicCharges=3;
    assert(!Workshop.Craft(0,Supplies,Loan));
    assert(Workshop.AvailableMaterials(Supplies)==4);
    Loan.TonicCharges=2;
    assert(Workshop.HasMaterial(0,Supplies));
    assert(Workshop.CanCraft(0,Supplies,Loan));
    assert(Workshop.CanCraft(0,Supplies,Loan));
    assert(Loan.TonicCharges==2);
    assert(Workshop.AvailableMaterials(Supplies)==4);
    assert(Workshop.RemainingFish(Supplies)==3);
    assert(!Workshop.CanCraft(1,Supplies,Loan));
    assert(Workshop.Craft(0,Supplies,Loan));
    assert(!Workshop.HasMaterial(0,Supplies));
    assert(!Workshop.CanCraft(0,Supplies,Loan));
    assert(Loan.TonicCharges==3);
    assert(!Workshop.Craft(0,Supplies,Loan));
    assert(!Workshop.Craft(1,Supplies,Loan));
    assert(Workshop.AvailableMaterials(Supplies)==3);
    assert(Loan.Claim(0,99));
    assert(Loan.Claim(1,99));
    assert(Workshop.Craft(1,Supplies,Loan));
    assert(Loan.Rarity(0)==3);
    assert(!Workshop.Craft(1,Supplies,Loan));
    assert(Workshop.Craft(2,Supplies,Loan));
    assert(Loan.Rarity(1)==3);
    assert(Workshop.AvailableMaterials(Supplies)==0);
    assert(Workshop.RemainingFish(Supplies)==1);
    assert(Supplies.Materials()==4 && Supplies.Catches()==3);
    assert(GatheringRank(-1)==1 && GatheringRank(0)==1 && GatheringRank(4)==2);
    assert(GatheringRank(35)==9 && GatheringRank(36)==10 && GatheringRank(1000)==10);
    assert(Workshop.RemainingSpecies(0,Supplies)==0);
    assert(Workshop.RemainingSpecies(1,Supplies)==0);
    assert(Workshop.RemainingSpecies(2,Supplies)==1);
    assert(Workshop.RemainingSpecies(-1,Supplies)==0);
    MoonfallOceanCrafting::FWorkshop MaxWorkshop;
    Loan.Codes[0]=MoonfallEquipmentLayout::EncodeFullItem(2,3,5,4);
    assert(!MaxWorkshop.Craft(1,Supplies,Loan));
    assert(MaxWorkshop.AvailableMaterials(Supplies)==4);
    // Replenishment increases cumulative earned stock, never refunds spent stock.
    assert(!Supplies.Collect(0,0,89.99));
    assert(!Supplies.Collect(0,0,-1));
    assert(!Supplies.Collect(0,0,std::numeric_limits<double>::quiet_NaN()));
    assert(Supplies.Collect(0,0,90));
    assert(!Supplies.Collect(0,0,90));
    assert(Supplies.Material(0)==2);
    assert(Workshop.AvailableMaterials(Supplies)==1);
    assert(Workshop.HasMaterial(0,Supplies));
    Loan.TonicCharges=2;
    assert(Workshop.Craft(0,Supplies,Loan));
    assert(Workshop.AvailableMaterials(Supplies)==0);
    assert(!Supplies.Collect(0,0,179.99));
    assert(Supplies.Collect(0,1,180));
    assert(Workshop.AvailableMaterials(Supplies)==1);
    MoonfallMoney::FWallet Coins;
    assert(Coins.Credit(12345)&&Coins.Gold()==1&&Coins.Silver()==23&&Coins.LooseCopper()==45);
    assert(!Coins.Debit(12346)&&!Coins.Credit(-1)&&Coins.Copper==12345);
    assert(Coins.Debit(345)&&Coins.Copper==12000);
    MoonfallMoney::FWallet Full{MoonfallMoney::MaxCoins};
    assert(!Full.Credit(1)&&!Full.Debit(0));
    assert(MoonfallMoney::EnemyReward(1,false,false)==100);
    assert(MoonfallMoney::EnemyReward(1,true,false)>100&&MoonfallMoney::EnemyReward(1,true,true)>350);
    assert(MoonfallMoney::EnemyReward(101,false,false)==0);
    static_assert(MoonfallMoney::EnemyReward(40,false,false)==685);
    static_assert(MoonfallMoney::EnemyReward(41,false,false)==693);
    static_assert(MoonfallMoney::EnemyReward(100,false,false)==1165);
    static_assert(MoonfallMoney::EnemyReward(0,true,true)==0);
    static_assert(MoonfallMoney::EnemyReward(100,true,false)==2330);
    static_assert(MoonfallMoney::EnemyReward(100,true,true)==3675);
    static_assert(MoonfallQuestXP::EnemyReward(1,false,false)==25);
    static_assert(MoonfallQuestXP::EnemyReward(41,false,false)==43);
    static_assert(MoonfallQuestXP::EnemyReward(100,false,false)==58);
    static_assert(MoonfallQuestXP::EnemyReward(100,true,false)==116);
    static_assert(MoonfallQuestXP::EnemyReward(100,true,true)==289);
    static_assert(MoonfallQuestXP::EnemyReward(0,false,false)==0);
    for(int L=2;L<=100;++L) {
      assert(MoonfallQuestXP::EnemyReward(L,false,false)>=MoonfallQuestXP::EnemyReward(L-1,false,false));
      assert(MoonfallMoney::EnemyReward(L,false,false)-MoonfallMoney::EnemyReward(L-1,false,false)==(L<=40?15:8));
      assert(MoonfallMoney::EnemyReward(L,true,true)==1200+25*(L-1));
      assert(MoonfallMoney::EnemyReward(L,true,false)==350+20*(L-1));
      assert(MoonfallMoney::EnemyReward(L,true,true)>MoonfallMoney::EnemyReward(L,true,false));
      assert(MoonfallMoney::EnemyReward(L,true,false)>MoonfallMoney::EnemyReward(L,false,false));
    }
    assert(MoonfallMoney::GearSalePrice(1,0,0)==40);
    assert(MoonfallMoney::GearSalePrice(25,5,3)==2430);
    assert(MoonfallMoney::GearSalePrice(26,5,3)==0);
    assert(MoonfallMoney::GearSalePrice(1,0,1)==0);
    assert(MoonfallMoney::GearSalePrice(1,6,0)==0);
    assert(MoonfallMoney::BoundedRewardCredit(100,0)==100);
    assert(MoonfallMoney::BoundedRewardCredit(100,MoonfallMoney::MaxCoins-1)==1);
    assert(MoonfallMoney::BoundedRewardCredit(100,MoonfallMoney::MaxCoins)==0);
    assert(MoonfallMoney::BoundedRewardCredit(-1,0)==0);
    assert(MoonfallMoney::BoundedRewardCredit(100,-1)==0);
    for(int Capacity=0;Capacity<=1000;++Capacity){
      const bool Valid=Capacity>=100&&Capacity<=500&&Capacity%50==0;
      assert(MoonfallMoney::ValidBagCapacity(Capacity)==Valid);
      assert(!MoonfallMoney::BagHasRoom(Capacity,Capacity));
      assert(MoonfallMoney::BagHasRoom(Capacity-1,Capacity)==Valid);
      assert(!MoonfallMoney::BagHasRoom(10000,Capacity));
      assert((MoonfallMoney::BagUpgradePrice(Capacity)>0)==(Valid&&Capacity<500));
    }
    for(int Count=-1;Count<=1001;++Count)assert(MoonfallMoney::VaultHasRoom(Count)==(Count>=0&&Count<1000));
    assert(MoonfallMoney::VaultPageSelection(0,0,1)==0);
    assert(MoonfallMoney::VaultPageSelection(0,1000,1)==25);
    assert(MoonfallMoney::VaultPageSelection(990,1000,1)==999);
    assert(MoonfallMoney::VaultPageSelection(5,1000,-1)==0);
    assert(MoonfallMoney::VaultPageSelection(999,1000,-1)==974);
    assert(MoonfallMoney::VaultPageSelection(-20,1000,0)==0);
    assert(MoonfallMoney::VaultPageSelection(5000,1000,0)==999);
    for(int Count=1;Count<=1000;++Count){
      for(int Index=0;Index<Count;++Index){
        const int Next=MoonfallMoney::VaultPageSelection(Index,Count,1);
        const int Prev=MoonfallMoney::VaultPageSelection(Index,Count,-1);
        assert(Next>=Index&&Next<Count&&Next-Index<=25);
        assert(Prev>=0&&Prev<=Index&&Index-Prev<=25);
      }
    }
    assert(MoonfallMoney::BagUpgradePrice(100)==1000);
    assert(MoonfallMoney::BagUpgradePrice(450)==11500);
    assert(MoonfallMoney::ContractReward(1,1)==100);
    assert(MoonfallMoney::ContractReward(30,100)==1175);
    assert(MoonfallMoney::ContractReward(0,1)==0&&MoonfallMoney::ContractReward(31,1)==0);
    assert(MoonfallMoney::ContractReward(1,0)==0&&MoonfallMoney::ContractReward(1,101)==0);
    for(int Cost=1;Cost<=30;++Cost)for(int L=1;L<=100;++L){
      const auto Reward=MoonfallMoney::ContractReward(Cost,L);
      assert(Reward>=100&&Reward<=1175);
      assert(MoonfallMoney::ContractCredit(Cost,L,0)==Reward);
      assert(MoonfallMoney::ContractCredit(Cost,L,MoonfallMoney::MaxCoins-1)==1);
      assert(MoonfallMoney::ContractCredit(Cost,L,MoonfallMoney::MaxCoins)==0);
      assert(MoonfallMoney::ContractCredit(Cost,L,-1)==0);
    }
    assert(MoonfallMoney::HistoricalSalePrice(1,1,0,0)==40);
    assert(MoonfallMoney::ValidHistoricalSale(1,25,5,3,2430));
    assert(!MoonfallMoney::ValidHistoricalSale(1,25,5,3,2431));
    assert(!MoonfallMoney::ValidHistoricalSale(2,1,0,0,40));
    assert(!MoonfallMoney::ValidHistoricalSale(1,0,0,0,0));
    for(int InvalidCount : {-1,13,2147483647}) {
      MoonfallMoney::FBuybackHistory InvalidHistory;
      InvalidHistory.Count=InvalidCount;
      assert(InvalidHistory.Get(0).Code==0 && InvalidHistory.Get(12).Code==0);
      assert(!InvalidHistory.Remove(0) && !InvalidHistory.Push(1,50));
      assert(InvalidHistory.Browse(0,1)==0 && InvalidHistory.Browse(0,-1)==0);
      assert(InvalidHistory.Count==InvalidCount);
    }
    MoonfallMoney::FBuybackHistory History;
    assert(!History.Push(0,50)&&!History.Push(1,-1)&&!History.Push(1,40,2));
    for(int I=1;I<=15;++I)assert(History.Push(I,I*10));
    assert(History.Count==12&&History.Get(0).Code==15&&History.Get(11).Code==4);
    assert(History.Browse(0,-1)==11&&History.Browse(11,1)==0);
    assert(!History.Remove(12)&&History.Remove(4)&&History.Get(4).Code==10);
    assert(History.Push(15,150)&&History.Get(0).Code==History.Get(1).Code);
    assert(History.Remove(0)&&History.Get(0).Code==15);
    while(History.Count)assert(History.Remove(0));
    assert(History.Get(0).Code==0&&History.Browse(0,1)==0);
    const MoonfallMoney::FTradeIntent Confirmed{0,1001,0,40,1};
    assert(Confirmed.Matches(Confirmed));
    assert(!Confirmed.Matches(MoonfallMoney::FTradeIntent{1,1001,0,40,1}));
    assert(!Confirmed.Matches(MoonfallMoney::FTradeIntent{0,1002,0,40,1}));
    assert(!Confirmed.Matches(MoonfallMoney::FTradeIntent{0,1001,1,40,1}));
    assert(!Confirmed.Matches(MoonfallMoney::FTradeIntent{0,1001,0,41,1}));
    assert(!Confirmed.Matches(MoonfallMoney::FTradeIntent{0,1001,0,40,2}));
    assert(!MoonfallMoney::FTradeIntent{}.Matches(MoonfallMoney::FTradeIntent{}));
    assert(MoonfallMoney::StockGroups==4);
    assert(MoonfallMoney::NextRestock(10000,0)==11800);
    assert(!MoonfallMoney::SpecialtyAvailable(11799,11800));
    assert(MoonfallMoney::SpecialtyAvailable(11800,11800));
    assert(!MoonfallMoney::SpecialtyAvailable(9999,11800));
    assert(!MoonfallMoney::SpecialtyAvailable(0,0));
    assert(!MoonfallMoney::SpecialtyAvailable(10000,-1));
    assert(MoonfallMoney::NextRestock(MoonfallMoney::MaxUtc,0)==0);
    for(int Step=0;Step<1800;++Step)assert(!MoonfallMoney::SpecialtyAvailable(10000+Step,11800));
    assert(MoonfallMoney::SpecialtySlot(1)==0&&MoonfallMoney::SpecialtySlot(2)==1&&MoonfallMoney::SpecialtySlot(3)==8);
    assert(MoonfallMoney::SpecialtyRarity(25,40)==2&&MoonfallMoney::SpecialtyRarity(24,40)==1);
    assert(MoonfallMoney::SpecialtyRarity(25,39)==1&&MoonfallMoney::SpecialtyRarity(1,100)==0);
    assert(MoonfallMoney::ReputationPricePercent(80)==80&&MoonfallMoney::ReputationPricePercent(-40)==120);
    for(int Standing=-100;Standing<=100;++Standing){
      for(int Tier=1;Tier<=25;++Tier){
        const auto Sale=MoonfallMoney::GearSalePrice(Tier,2,1);
        const auto Buy=MoonfallMoney::FactionPurchasePrice(Tier,2,1,Standing);
        assert(Buy>Sale&&Buy<=Sale*4);
      }
    }
    assert(MoonfallMoney::VendorTier(1)==1&&MoonfallMoney::VendorTier(100)==20);
    assert(MoonfallMoney::VendorTier(0)==0&&MoonfallMoney::VendorTier(101)==0);
    assert(MoonfallMoney::TradeMode(0)==1&&MoonfallMoney::TradeMode(1)==2&&MoonfallMoney::TradeMode(2)==0);
    for(int Tier=1;Tier<=25;++Tier)for(int Rarity=0;Rarity<=5;++Rarity)for(int Trait=0;Trait<=3;++Trait){
      const auto Sell=MoonfallMoney::GearSalePrice(Tier,Rarity,Trait);
      const auto Buy=MoonfallMoney::GearPurchasePrice(Tier,Rarity,Trait);
      assert(Sell==0?Buy==0:Buy>Sell);
      if(Sell>0){
        MoonfallMoney::FWallet Trade{Buy};
        assert(Trade.Debit(Buy)&&Trade.Credit(Sell)&&Trade.Copper<Buy);
        assert(Trade.Debit(Sell)&&Trade.Copper==0);
      }
    }
    using namespace MoonfallFishing;
    assert(!InCastRange(9999.0,850.f) && InCastRange(10000.0,850.f));
    assert(InCastRange(850.0*850.0,850.f) && !InCastRange(851.0*851.0,850.f));
    assert(!InCastRange(std::numeric_limits<double>::quiet_NaN(),850.f));
    assert(OnCastSurface(50,50,2,0,0,100,100,0));
    assert(!OnCastSurface(20,50,2,0,0,100,100,0));
    assert(!OnCastSurface(50,50,4,0,0,100,100,0));
    assert(!OnCastSurface(50,50,2,0,0,40,40,0));
    assert(!OnCastSurface(50,50,2,0,0,100,100,std::numeric_limits<double>::quiet_NaN()));
    // Reel completion is a one-shot event for automatic stock awards.
    assert(EndNotice(EStage::Bite,EStage::Idle,true,10)==EEndNotice::Escaped);
    assert(EndNotice(EStage::Reeling,EStage::Idle,false,10)==EEndNotice::Interrupted);
    assert(EndNotice(EStage::Reeling,EStage::Idle,true,10)==EEndNotice::None);
    assert(EndNotice(EStage::Waiting,EStage::Bite,true,10)==EEndNotice::None);
    assert(EndNotice(EStage::Waiting,EStage::Idle,false,10)==EEndNotice::Interrupted);
    FSession AutoLootCast;
    MoonfallOceanGathering::FCollection AutoLootStock;
    assert(AutoLootCast.Start(1,2));
    assert(!AutoLootCast.Advance(3,true));
    assert(AutoLootCast.Hook(3));
    if(AutoLootCast.Advance(4.5,true)) assert(AutoLootStock.Catch(0,0));
    if(AutoLootCast.Advance(5,true)) assert(AutoLootStock.Catch(0,0));
    assert(AutoLootStock.Catches()==1 && AutoLootStock.Species(0)==1);
    FSession BoundaryCast;
    assert(BoundaryCast.Start(5,2));
    assert(!BoundaryCast.Hook(6.999));
    assert(BoundaryCast.Hook(7) && BoundaryCast.Stage==EStage::Reeling);
    assert(!BoundaryCast.Hook(7.1));
    assert(BoundaryCast.Advance(8.5,true));
    FSession Cast;
    assert(!Cast.Start(0,1));
    assert(Cast.Start(10,3));
    assert(!Cast.Hook(11));
    assert(!Cast.Advance(12,true) && Cast.Stage==EStage::Waiting);
    assert(!Cast.Advance(13,true) && Cast.Stage==EStage::Bite);
    assert(Cast.Hook(15) && Cast.Stage==EStage::Reeling);
    assert(!Cast.Advance(16,true));
    assert(Cast.Advance(16.5,true) && Cast.Stage==EStage::Idle);
    assert(!Cast.Advance(17,true));
    assert(Cast.Start(20,2));
    assert(!Cast.Advance(22,true));
    assert(!Cast.Advance(27,true) && Cast.Stage==EStage::Bite);
    assert(!Cast.Advance(32,true) && Cast.Stage==EStage::Idle);
    assert(Cast.Start(30,3));
    assert(!Cast.Advance(31,false) && Cast.Stage==EStage::Idle);
    assert(!Cast.Start(std::numeric_limits<double>::quiet_NaN(),3));
    for(int Id=0;Id<SchoolCount;++Id) {
        auto A=SchoolPosition(Id,0,6000,4000),B=SchoolPosition(Id,30,6000,4000);
        assert(A.X>0 && A.X<6000 && A.Y>0 && A.Y<4000);
        assert(A.X!=B.X || A.Y!=B.Y);
        assert(SchoolSpecies(Id)==Id%3);
    }
    assert(SchoolSpecies(-1)==-1 && SchoolSpecies(8)==-1);
    assert(SchoolPosition(0,-1,6000,4000).X==0);
    assert(SchoolWait(7)==3.5 && SchoolWait(2)==2);
    assert(ReelProgress(0,1,2)==0 && ReelProgress(1.5,1,2)==0.5 && ReelProgress(3,1,2)==1);
    assert(ReelProgress(1,2,2)==0 && ReelProgress(std::numeric_limits<double>::quiet_NaN(),1,2)==0);
    assert(RippleRadius(0,false,false)==6 && RippleRadius(0.5,false,false)==12);
    assert(RippleRadius(0.5,true,true)==18 && RippleRadius(0.9,false,true)==10);
    FSchoolStock SchoolStock;
    for(int I=0;I<SchoolCapacity;++I) assert(SchoolStock.Take(0,10));
    assert(!SchoolStock.Available(0,99.99) && !SchoolStock.Take(0,99.99));
    assert(SchoolStock.Available(1,10) && SchoolStock.Available(0,100));
    assert(SchoolStock.Take(0,100) && SchoolStock.Used[0]==1);
    assert(!SchoolStock.Take(-1,100) && !SchoolStock.Take(8,100));
    assert(!SchoolStock.Take(1,std::numeric_limits<double>::quiet_NaN()));
    assert(TrophyChance(0,false,0)==2 && TrophyChance(27,true,1)==13);
    MoonfallOceanGathering::FCollection Trophy;
    assert(Trophy.Catch(0,0,1,true) && Trophy.LastSpecies==1 && Trophy.LastTrophy && Trophy.TrophyCatches==1);
    assert(Trophy.Catch(0,0) && !Trophy.LastTrophy && Trophy.TrophyCatches==1 && Trophy.Catches()==2);
    assert(Trophy.Trophies(1)==1 && Trophy.Trophies(0)==0 && Trophy.Trophies(3)==0);
    assert(Trophy.DiscoveredSpecies()==2);
    assert(LegendarySpecies(17,0,0,0)==-1);
    assert(LegendarySpecies(18,0,0,2)==0);
    assert(LegendarySpecies(18,1,1,0)==1);
    assert(LegendarySpecies(18,2,2,0)==2);
    assert(LegendarySpecies(18,2,1,0)==-1 && LegendarySpecies(18,0,0,3)==-1);
    assert(LegendarySpecies(18,-1,0,0)==-1 && LegendarySpecies(18,0,0,-1)==-1);
    FCollection LegendaryLog;
    assert(LegendaryLog.Catch(0,99,-1,false,0));
    assert(LegendaryLog.LastLegendary && LegendaryLog.LastSpecies==0 && LegendaryLog.TrophyCatches==1);
    assert(LegendaryLog.Catch(0,99,-1,false,0));
    assert(!LegendaryLog.LastLegendary && LegendaryLog.Legendaries()==1);
    assert(LegendaryLog.Catch(1,0,1,false,1) && LegendaryLog.Catch(2,0,2,false,2));
    assert(LegendaryLog.Legendaries()==3 && LegendaryLog.Catches()==4);
    assert(!LegendaryLog.Catch(0,0,-1,false,3));
    assert(TrophyChance(27,true,1,true)==18);
    assert(LegendarySpecies(18,0,0,4,true)==0 && LegendarySpecies(18,0,0,5,true)==-1);
    // Legendary mastery improves odds, never bypasses school/activity gates.
    for(int Caught=0;Caught<=30;++Caught)
     for(bool Baited:{false,true})
      for(int School=0;School<SchoolCount;++School)
       for(int Activity=0;Activity<3;++Activity){
        int Hits=0;
        for(int Roll=0;Roll<100;++Roll)
         Hits+=int(LegendarySpecies(Caught,School,Activity,Roll,Baited)==Activity);
        const int ExpectedChance=Caught<18?0:Caught<27?(Baited?5:3):(Baited?8:5);
        assert(Hits==(SchoolSpecies(School)==Activity?ExpectedChance:0));
       }

    MoonfallOceanCrafting::FWorkshop BaitWorkshop;
    FCollection BaitMaterials;
    MoonfallAquaticRewards::FSessionGear BaitGear;
    assert(!BaitWorkshop.Craft(3,BaitMaterials,BaitGear));
    for(int Id=0;Id<BaseNodeCount;++Id) assert(BaitMaterials.Collect(Id,0,0));
    assert(BaitWorkshop.CanCraft(3,BaitMaterials,BaitGear) && BaitWorkshop.Bait==0);
    assert(BaitWorkshop.Craft(3,BaitMaterials,BaitGear) && BaitWorkshop.Bait==5);
    assert(BaitWorkshop.AvailableMaterials(BaitMaterials)==10);
    assert(BaitWorkshop.UseBait() && BaitWorkshop.Bait==4);
    BaitWorkshop.Bait=20;
    assert(!BaitWorkshop.Craft(3,BaitMaterials,BaitGear));
    assert(BaitWorkshop.AvailableMaterials(BaitMaterials)==10);
    BaitWorkshop.Bait=0;
    assert(!BaitWorkshop.UseBait());
    // All newly recorded crafts must be successful and consume real stock.
    MoonfallOceanCrafting::FWorkshop Jobs;
    FCollection JobSupplies;
    MoonfallAquaticRewards::FSessionGear JobGear;
    assert(!Jobs.Craft(4,JobSupplies,JobGear) && Jobs.CookingCrafts==0);
    for(int I=0;I<BaseNodeCount;++I) assert(JobSupplies.Collect(I,0,0));
    for(int I=0;I<5;++I) assert(JobSupplies.Catch(0,0));
    assert(Jobs.CanCraft(4,JobSupplies,JobGear) && Jobs.CookingCrafts==0);
    assert(Jobs.Craft(4,JobSupplies,JobGear) && Jobs.Provisions==1 && Jobs.CookingCrafts==1);
    assert(Jobs.ConsumeProvision() && !Jobs.ConsumeProvision() && Jobs.CookingCrafts==1);
    assert(Jobs.Craft(0,JobSupplies,JobGear) && Jobs.AlchemyCrafts==1);
    assert(JobGear.Claim(0,99) && Jobs.Craft(1,JobSupplies,JobGear) && Jobs.SmithingCrafts==1);
    assert(!Jobs.Deliver(-1,JobSupplies,JobGear) && !Jobs.Deliver(9,JobSupplies,JobGear));
    assert(Jobs.Deliver(0,JobSupplies,JobGear) && JobGear.TonicCharges==3);
    const int FishAfterDelivery=Jobs.RemainingFish(JobSupplies);
    assert(!Jobs.Deliver(0,JobSupplies,JobGear) && Jobs.ContractCount()==1);
    assert(Jobs.RemainingFish(JobSupplies)==FishAfterDelivery);
    assert(!Jobs.Craft(4,JobSupplies,JobGear) && Jobs.CookingCrafts==1);
    MoonfallProfessionLedger::FSnapshot NewSave,NewRead;
    NewSave.Gathering=JobSupplies; NewSave.Workshop=Jobs; NewSave.Gear=JobGear;
    assert(NewSave.Regions.Visit(0) && NewSave.Regions.Fish(0) && NewSave.Regions.Gather(0));
    int NewLedger[MoonfallProfessionLedger::Count]={};
    assert(NewSave.Guardians.Record(0,2));
    assert(NewSave.Guardians.Record(0,0));
    assert(NewSave.Sightings.Discover(2));
    assert(NewSave.Sightings.Discover(0));
    NewSave.Encode(NewLedger);
    assert(NewRead.Decode(NewLedger,MoonfallProfessionLedger::Count));
    assert(NewRead.Workshop.CookingCrafts==1 && NewRead.Workshop.AlchemyCrafts==1);
    assert(NewRead.Workshop.SmithingCrafts==1 && NewRead.Workshop.HasDelivered(0));
    assert(NewRead.Guardians.Count()==1&&NewRead.Guardians.SpeciesCount()==2);
    assert(NewRead.Guardians.SlotSpecies(0)==2);
    assert(NewRead.Decode(NewLedger,MoonfallProfessionLedger::CraftCount));
    assert(NewRead.Guardians.Count()==0&&NewRead.Workshop.HasDelivered(0));
    assert(NewRead.Decode(NewLedger,MoonfallProfessionLedger::RegionalCount));
    assert(NewRead.Workshop.CookingCrafts==0 && NewRead.Workshop.ContractCount()==0);
    assert(NewRead.Regions.Complete(0));
    NewLedger[MoonfallProfessionLedger::CraftCount+1]=0;
    assert(!NewRead.Decode(NewLedger,MoonfallProfessionLedger::Count));
    NewLedger[MoonfallProfessionLedger::CraftCount+1]=5;
    NewLedger[MoonfallProfessionLedger::CraftCount-1]=2;
    assert(!NewRead.Decode(NewLedger,MoonfallProfessionLedger::Count));
    assert(NewRead.Workshop.ContractCount()==0);
    MoonfallProfessionLedger::FSnapshot Snapshot,Restored;
    Snapshot.Gathering=BaitMaterials; Snapshot.Workshop=BaitWorkshop;
    Snapshot.Gathering.Catch(0,0,0,true,0);
    Snapshot.Gear.Claim(0,99);
    assert(Snapshot.Regions.Visit(0) && Snapshot.Regions.Fish(0) && Snapshot.Regions.Gather(0));
    assert(!Snapshot.Regions.Visit(0) && Snapshot.Regions.Complete(0) && Snapshot.Regions.Completed()==1);
    assert(!Snapshot.Regions.Visit(9) && !Snapshot.Regions.Fish(-1));
    int Ledger[MoonfallProfessionLedger::Count]={};
    Snapshot.Encode(Ledger);
    assert(Restored.Decode(Ledger,MoonfallProfessionLedger::Count));
    assert(Restored.Gathering.HasLegendary(0) && Restored.Gathering.TrophyCatches==1);
    assert(Restored.Regions.Complete(0));
    assert(Restored.Regions.Milestones(0)==3 && Restored.Regions.HasVisited(0));
    assert(Restored.Regions.Milestones(-1)==0 && !Restored.Regions.HasVisited(9));
    assert(Restored.Regions.Fish(1) && Restored.Regions.Milestones(1)==1 && !Restored.Regions.HasVisited(1));
    MoonfallProfessionLedger::FSnapshot Migrated;
    assert(Migrated.Decode(Ledger,MoonfallProfessionLedger::LegacyCount));
    assert(Migrated.Regions.Completed()==0 && Migrated.Gathering.HasLegendary(0));
    assert(Restored.Workshop.AvailableMaterials(Restored.Gathering)==10 && Restored.Gear.Count()==1);
    Ledger[4]=100;
    assert(!Restored.Decode(Ledger,MoonfallProfessionLedger::Count));
    assert(Restored.Gathering.HasLegendary(0));
    assert(!Restored.Decode(Ledger,MoonfallProfessionLedger::Count-1));
    assert(Workshop.RemainingMaterial(0,Supplies)==1 && Workshop.RemainingMaterial(-1,Supplies)==0);
    MoonfallOceanGathering::FCollection SchoolCatch;
    assert(SchoolCatch.Catch(0,0,2) && SchoolCatch.Species(2)==1);
    assert(!SchoolCatch.Catch(0,0,3));
    assert(Rank(-1)==1 && Rank(0)==1 && Rank(3)==2 && Rank(27)==10 && Rank(30)==10);
    assert(CastWait(1,0)==7.0 && CastWait(0,30)==2.0 && CastWait(1,30)<5.0);
    assert(BiteSeconds(0)==10.0 && BiteSeconds(30)==14.5);
    assert(RodTier(0)==1 && RodTier(9)==2 && RodTier(18)==3 && RodTier(27)==4);
    assert(CastReach(0)==850.f && CastReach(27)==1150.f);
    assert(ToolTier(0)==1 && ToolTier(12)==2 && ToolTier(24)==3 && ToolTier(36)==4);
    assert(RecoverySeconds(0)==90.f && RecoverySeconds(36)==60.f);
    FCollection AdvancedGathering;
    AdvancedGathering.Harvested[0]=36;
    assert(AdvancedGathering.Collect(0,0,100));
    assert(AdvancedGathering.RemainingCooldown(0,100)==60);
    assert(!AdvancedGathering.Collect(0,0,159.99));
    assert(AdvancedGathering.Collect(0,0,160));
    assert(Cast.Start(40,2,30));
    assert(!Cast.Advance(42,true) && Cast.Stage==EStage::Bite);
    assert(Cast.Hook(56) && Cast.Stage==EStage::Reeling);
    assert(Cast.Advance(57.5,true));
    assert(!Cast.Advance(58,true));
    assert(!Cast.Start(std::numeric_limits<double>::max(),3));
    assert(Cast.Start(60,2));
    assert(!Cast.Advance(62,true));
    assert(!Cast.Hook(61.99));
    assert(!Cast.Advance(59,true) && Cast.Stage==EStage::Idle);
    assert(Cast.Start(70,2));
    assert(!Cast.Advance(std::numeric_limits<double>::max(),true) && Cast.Stage==EStage::Idle);
    // A late tick may preserve the full accessible window, but not resurrect a stale cast.
    for(int Catches=0;Catches<=27;++Catches){
        const double Window=BiteSeconds(Catches);
        FSession TimingCast{};
        assert(TimingCast.Start(100,2,Catches));
        assert(!TimingCast.Advance(102.25,true)&&TimingCast.Stage==EStage::Bite);
        assert(TimingCast.Deadline==102.25+Window);
        assert(!TimingCast.Hook(TimingCast.Deadline)&&TimingCast.Stage==EStage::Idle);
        assert(TimingCast.Start(200,2,Catches));
        assert(!TimingCast.Hook(202+Window)&&TimingCast.Stage==EStage::Idle);
        assert(TimingCast.Start(300,2,Catches));
        assert(!TimingCast.Advance(302+Window,true)&&TimingCast.Stage==EStage::Idle);
        assert(TimingCast.Start(400,2,Catches));
        assert(TimingCast.Hook(402));
        TimingCast.Deadline=402.1;
        assert(!TimingCast.Advance(404,true)&&TimingCast.Stage==EStage::Idle);
        assert(TimingCast.Start(500,2,Catches));
        assert(TimingCast.Hook(502));
        TimingCast.Deadline=600;
        assert(!TimingCast.Advance(600,true)&&TimingCast.Stage==EStage::Idle);
    }
    for(int I=0;I<MoonfallNorth::ZoneCount;++I) {
        assert(MoonfallRegionalFishing::Preferred(I,10)>=0);
        assert(MoonfallRegionalFishing::TrophyBonus(I,10,true)>=1);
        assert(MoonfallRegionalFishing::TrophyBonus(I,10,false)==0);
    }
    assert(MoonfallRegionalFishing::Preferred(8,7)==-1);
    assert(MoonfallRegionalFishing::Preferred(8,8)==0);
    assert(MoonfallRegionalFishing::Preferred(-1,10)==-1);
    FCollection Regional;
    for(int Province=0;Province<9;++Province)
      for(int Type=0;Type<4;++Type) {
        const int Id=RegionalNode(Province,Type);
        assert(Id>=BaseNodeCount && MaterialType(Id)==Type);
        assert(Regional.Collect(Id,0,0));
        assert(!Regional.Collect(Id,0,0));
      }
    assert(Regional.Materials()==36 && RegionalNode(9,0)==-1 && RegionalNode(0,4)==-1);
    for(int I=0;I<MoonfallNorth::ZoneCount;++I) {
      const auto Rect=MoonfallRegionalAtlas::Node(I,800,600);
      assert(MoonfallRegionalAtlas::Hit(Rect.X+Rect.W/2,Rect.Y+Rect.H/2,800,600)==I);
    }
    assert(MoonfallRegionalAtlas::Step(-1,1,5)==0);
    assert(MoonfallRegionalAtlas::Step(0,1,5)==2);
    assert(MoonfallRegionalAtlas::Step(2,1,5)==-1);
    assert(MoonfallRegionalAtlas::Step(-1,-1,5)==2);
    assert(MoonfallRegionalAtlas::Step(-1,1,0)==-1);
    // Every discovery mask must traverse exactly its available provinces,
    // in both directions, before returning to the clear-waypoint slot.
    for(unsigned Mask=0;Mask<(1u<<MoonfallNorth::ZoneCount);++Mask) {
      for(int Direction : {-1,1}) {
        int Current=-1;
        for(int I=0;I<MoonfallNorth::ZoneCount;++I) {
          const int Expected=Direction==1?I:MoonfallNorth::ZoneCount-1-I;
          if(!(Mask&(1u<<Expected))) continue;
          Current=MoonfallRegionalAtlas::Step(Current,Direction,Mask);
          assert(Current==Expected);
        }
        assert(MoonfallRegionalAtlas::Step(Current,Direction,Mask)==-1);
      }
    }
    assert(MoonfallRegionalAtlas::Step(-1,0,~0u)==-1);
    assert(MoonfallRegionalAtlas::Step(999,1,1u)==0);
    {
     MoonfallOceanGathering::FCollection Minerals;
     Minerals.Harvested[1]=Minerals.Harvested[2]=Minerals.Harvested[3]=1;
     MoonfallOceanCrafting::FWorkshop Smith;
     MoonfallAquaticRewards::FSessionGear Armor;
     assert(!MoonfallOceanCrafting::HuntUnlocked(5,1)&&MoonfallOceanCrafting::HuntUnlocked(5,2));
     assert(!Smith.Craft(5,Minerals,Armor)&&Armor.Claim(2,99));
     assert(Smith.Craft(5,Minerals,Armor)&&Armor.Rarity(2)==3);
     assert(Smith.Spent[1]==1&&Smith.Spent[2]==1&&Smith.Spent[3]==1&&Smith.SmithingCrafts==1);
     assert(!Smith.Craft(5,Minerals,Armor)&&!Smith.CraftBatch(5,2,Minerals,Armor));
    }
    {
      using namespace MoonfallOceanCrafting;
      MoonfallProfessionLedger::FSnapshot S;
      for(int I=0;I<4;++I)S.Gathering.Harvested[I]=10;
      S.Gathering.Fish[0]=10;
      assert(S.Workshop.Craft(8,S.Gathering,S.Gear));
      assert(S.Workshop.CraftBatch(9,2,S.Gathering,S.Gear));
      assert(S.Workshop.Craft(11,S.Gathering,S.Gear));
      int Encoded[MoonfallProfessionLedger::Count]{};
      S.Encode(Encoded);
      MoonfallProfessionLedger::FSnapshot AdvancedRestored;
      assert(AdvancedRestored.Decode(Encoded,MoonfallProfessionLedger::Count));
      assert(AdvancedRestored.Workshop.Provisions==4&&AdvancedRestored.Workshop.CookingCrafts==2);
      assert(AdvancedRestored.Gear.TonicCharges==2&&AdvancedRestored.Workshop.Bait==15);
      assert(!AdvancedRestored.Workshop.Craft(9,AdvancedRestored.Gathering,AdvancedRestored.Gear));
      for(int Id=0;Id<RecipeCount;++Id)
       assert(RecipeAtRow(RecipePageFor(Id),Id%RecipesPerPage)==Id);
    }
    {
      using namespace MoonfallOceanCrafting;
      for(int Id=RecipeCount;Id<RecipeCount+WorkshopGeneratedCount;++Id){
        const int Family=FormulaFamily(Id),Variant=FormulaVariant(Id);
        int Key=0,Place=1;
        for(int I=0;I<4;++I){
          const int Cost=MaterialCost(Id,I)-int(I==(Family==2?3:0));
          assert(Cost>=0&&Cost<=20);
          Key+=Cost*Place;Place*=21;
        }
        assert(Key==Variant&&MaterialMask(Id)!=0&&FormulaRank(Id)>=1&&FormulaRank(Id)<=10);
        assert(BrowseFormula(BrowseFormula(Id,4000),-4000)==Id);
        assert(BrowseFamily(BrowseFamily(Id,1),-1)==Id);
        assert(ProfessionTrack(Id)==(Family==0?3:Family==1?4:Family==2?5:0));
      }
      for(int Family=0;Family<4;++Family){
        MoonfallProfessionLedger::FSnapshot GeneratedState;
        for(int I=0;I<4;++I)GeneratedState.Gathering.Harvested[I]=30;
        GeneratedState.Gathering.Fish[0]=10;
        const int Id=RecipeCount+Family+4*22222;
        const auto Q=Quote(GeneratedState.Workshop,Id,10,3,GeneratedState.Gathering,GeneratedState.Gear);
        assert(Q.Ready());
        const auto P=PreviewBatch(GeneratedState.Workshop,Id,1,Q,GeneratedState.Gathering,GeneratedState.Gear);
        assert(P.Ready&&GeneratedState.Workshop.Craft(Id,GeneratedState.Gathering,GeneratedState.Gear));
        for(int I=0;I<4;++I)assert(P.MaterialCost[I]==MaterialCost(Id,I)&&GeneratedState.Workshop.Spent[I]==P.MaterialCost[I]);
        assert(P.ProfessionActions==(Family==3?0:1));
        int FormulaLedger[MoonfallProfessionLedger::Count]{};
        GeneratedState.Encode(FormulaLedger);
        MoonfallProfessionLedger::FSnapshot FormulaRestored;
        assert(FormulaRestored.Decode(FormulaLedger,MoonfallProfessionLedger::Count));
      }
    }
    {
      using namespace MoonfallOceanCrafting;
      const int First=RecipeCount+WorkshopGeneratedCount;
      for(int Id=First;Id<ExtensionStart;++Id){
        const int Family=FieldType(Id);
        int Key=0,Place=1;
        for(int I=0;I<4;++I){
          const int Digit=MaterialCost(Id,I)-int(I==(Family==0?0:Family==1?3:2));
          assert(Digit>=0&&Digit<=21);
          Key+=Digit*Place;Place*=22;
        }
        assert(Key==FormulaVariant(Id)&&FieldYield(Id)>=1&&FieldYield(Id)<=4);
        assert(BrowseFamily(BrowseFamily(Id,1),-1)==Id);
        assert(ProfessionTrack(Id)==(Family==2?6:Family+1));
      }
      MoonfallProfessionLedger::FSnapshot FieldState;
      for(int I=0;I<4;++I)FieldState.Gathering.Harvested[I]=30;
      for(int Type=0;Type<3;++Type){
        const int Id=First+Type;
        const auto Q=Quote(FieldState.Workshop,Id,1,1,FieldState.Gathering,FieldState.Gear);
        assert(Q.Ready()&&FieldState.Workshop.CraftBatch(Id,2,FieldState.Gathering,FieldState.Gear));
        assert(FieldState.Workshop.FieldStock(Type)==2);
      }
      const int Kit=FieldState.Workshop.AvailableFieldKit(0);
      assert(Kit==0&&FieldState.Gathering.Collect(0,0,0,0,true));
      assert(FieldState.Workshop.UseFieldKit(Kit)&&FieldState.Workshop.FieldStock(0)==1);
      assert(FieldState.Gathering.RemainingCooldown(0,0)==75);
      assert(!FieldState.Gathering.Collect(0,0,1,0,true));
      assert(FieldState.Workshop.FieldStock(0)==1);
      int FieldLedger[MoonfallProfessionLedger::Count]{};
      FieldState.Encode(FieldLedger);
      MoonfallProfessionLedger::FSnapshot FieldRestored;
      assert(FieldRestored.Decode(FieldLedger,MoonfallProfessionLedger::Count));
      assert(FieldRestored.Workshop.FieldStock(0)==1&&FieldRestored.Workshop.FieldStock(2)==2);
      assert(FieldRestored.Decode(FieldLedger,MoonfallProfessionLedger::GuardianCount));
      assert(FieldRestored.Workshop.FieldStock(0)==0&&FieldRestored.Workshop.FieldStock(2)==0);
      FieldLedger[MoonfallProfessionLedger::GuardianCount]=21;
      assert(!FieldRestored.Decode(FieldLedger,MoonfallProfessionLedger::Count));
      FieldLedger[MoonfallProfessionLedger::GuardianCount]=20;
      assert(!FieldRestored.Decode(FieldLedger,MoonfallProfessionLedger::Count));
    }
    assert(MoonfallProfessionUI::Rows(280)==2);
    assert(MoonfallProfessionUI::Rows(860)==29);
    assert(MoonfallProfessionUI::Rows(1000)==35);
    assert(MoonfallProfessionUI::Rows(1100)==40);
    assert(MoonfallProfessionUI::Rows(1200)==44);
    assert(MoonfallProfessionUI::Rows(1400)==52);
    for(int Step=3;Step<=5;++Step)for(int Limit=1;Limit<=10;++Limit)
     for(int Actions=0;Actions<=100;++Actions){
      const auto M=MoonfallProfessionProgress::MasteryRoadmap(Actions,Step,Limit);
      const int Earned=std::min(10,1+Actions/Step);
      const int Rank=std::min(Earned,Limit);
      const int Next=Rank==10?0:Rank<4?4:Rank<7?7:10;
      assert(M.Valid&&M.CurrentRank==Rank&&M.TargetRank==Next);
      assert(M.BankedRanks==Earned-Rank);
      assert(M.ActionsLeft==std::max(0,(Next-1)*Step-Actions));
      assert(M.FoliosLeft==std::max(0,Next-Limit));
     }
    for(int General=0;General<=40;++General)for(int Specialty=0;Specialty<=40;++Specialty){
     const float Ordinary=MoonfallOceanGathering::SpecializedRecovery(General,Specialty,false);
     const float Prepared=MoonfallOceanGathering::SpecializedRecovery(General,Specialty,true);
     assert(Ordinary>=45&&Ordinary<=90&&Prepared>=30&&Prepared==Ordinary-15);
     MoonfallOceanGathering::FCollection Node;
     assert(Node.Collect(0,0,0,General,true,Specialty));
     assert(Node.RemainingCooldown(0,0)==Prepared);
     assert(!Node.Collect(0,0,Prepared-0.01,General,true,Specialty));
     assert(Node.Collect(0,0,Prepared,General,true,Specialty));
     assert(Node.Material(0)==2);
    }
    // Dedicated supplies gain a rank-seven bonus without breaking the renewal floor.
    for(int General=0;General<=40;++General)for(int Specialty=0;Specialty<=40;++Specialty)
     for(bool Mastered:{false,true}){
      using namespace MoonfallOceanGathering;
      const float Base=SpecializedRecovery(General,Specialty,false,Mastered);
      const float Generic=SpecializedRecovery(General,Specialty,true,Mastered);
      const float Dedicated=SpecializedRecovery(General,Specialty,true,Mastered,true);
      const float Expected=Generic-(Specialty>=36?8.f:Specialty>=24?5.f:Specialty>=12?2.f:0.f);
      assert(Dedicated==(Expected<30.f?30.f:Expected));
      assert(BenefitsFromKit(General,Specialty,Mastered,true)==(Dedicated<Base));
      assert(SpecializedRecovery(General,Specialty,false,Mastered,true)==Base);
      FCollection SpecialistNode{};
      assert(SpecialistNode.Collect(0,0,0,General,true,Specialty,Mastered,true));
      assert(SpecialistNode.RemainingCooldown(0,0)==Dedicated);
     }
    assert(MoonfallProfessionUI::Start(99,2)==50);
    assert(MoonfallProfessionUI::Step(50,2,1)==50);
    assert(MoonfallProfessionUI::Step(22,40,-1)==11);
    assert(MoonfallProfessionUI::Step(1,40,-1)==0);
    assert(MoonfallProfessionUI::Step(22,43,-1)==8);
    for(int Height=280;Height<=2160;++Height) {
     const int Rows=MoonfallProfessionUI::Rows(float(Height));
     int Offset=0;
     for(int Step=0;Step<MoonfallProfessionUI::LineCount;++Step)
      Offset=MoonfallProfessionUI::Step(Offset,Rows,1);
     assert(Offset+Rows==MoonfallProfessionUI::LineCount);
     for(int Step=0;Step<MoonfallProfessionUI::LineCount;++Step)
      Offset=MoonfallProfessionUI::Step(Offset,Rows,-1);
     assert(Offset==0);
    }
    {
     namespace N=MoonfallNorth;
     namespace A=MoonfallRegionalAtlas;
     for(unsigned Mask=0;Mask<512;++Mask)for(int Start=0;Start<N::ZoneCount;++Start){
      int Distance[N::ZoneCount]{};
      for(int I=0;I<N::ZoneCount;++I)Distance[I]=100;
      if(Mask&(1u<<Start))Distance[Start]=0;
      for(int Pass=0;Pass<N::ZoneCount;++Pass)
       for(int From=0;From<N::ZoneCount;++From)for(int To=0;To<N::ZoneCount;++To)
        if((Mask&(1u<<From))&&(Mask&(1u<<To))&&N::Linked(From,To)&&Distance[From]+1<Distance[To])
         Distance[To]=Distance[From]+1;
      for(int Goal=0;Goal<N::ZoneCount;++Goal){
       const auto R=A::KnownRoute(Start,Goal,Mask);
       assert(R.Length==(Distance[Goal]==100?0:Distance[Goal]+1));
       if(R.Length==0)continue;
       assert(R.Stops[0]==Start&&R.Stops[R.Length-1]==Goal);
       unsigned Used=0;
       for(int I=0;I<R.Length;++I){
        const int P=R.Stops[I];assert(N::ValidZone(P));
        assert((Mask&(1u<<P))&&!(Used&(1u<<P)));Used|=1u<<P;
        if(I>0)assert(N::Linked(R.Stops[I-1],P)&&A::RouteEdge(R,R.Stops[I-1],P));
       }
      }
     }
     assert(A::KnownRoute(-1,0,511).Length==0);
     assert(A::KnownRoute(0,9,511).Length==0);
     for(int H=320;H<=650;++H)for(int I=0;I<N::ZoneCount;++I){
      const auto R=A::Node(I,300,float(H));assert(R.Y+R.H<float(H)-40.f);
     }
    }
    {
     namespace G=MoonfallOceanGathering;
     namespace F=MoonfallFishing;
     namespace R=MoonfallRegionalResourceForecast;
     G::FCollection Collection{};
     F::FSchoolStock Banks[10]{};
     for(int Province=0;Province<9;++Province)for(unsigned Ready=0;Ready<16;++Ready){
      for(int Type=0;Type<4;++Type)
       Collection.ReadyAt[G::RegionalNode(Province,Type)]=(Ready&(1u<<Type))?100.0:110.0+Type;
      for(int School=0;School<F::SchoolCount;++School){
       Banks[Province+1].Used[School]=F::SchoolCapacity;
       Banks[Province+1].RecoverAt[School]=120.0+School;
      }
      Banks[Province+1].Used[2]=1;
      const auto P=R::Read(Collection,Banks,Province,1u<<Province,100.0);
      assert(P.Valid&&P.ReadyMaterials==Ready&&P.SchoolStock==3&&P.NextSchoolSeconds==20.0);
      double Next=-1;
      for(int Type=0;Type<4;++Type)if(!(Ready&(1u<<Type))){Next=10.0+Type;break;}
      assert(P.NextMaterialSeconds==Next&&P.CappedMaterials==0);
      for(int Type=0;Type<4;++Type)
       assert(P.MaterialSeconds[Type]==((Ready&(1u<<Type))?0.0:10.0+Type));
      assert(!R::Read(Collection,Banks,Province,0,100.0).Valid);
      const auto Renewed=R::Read(Collection,Banks,Province,1u<<Province,130.0);
      // Partially depleted schools also renew at their armed deadline.
      assert(Renewed.Valid&&Renewed.ReadyMaterials==15&&Renewed.SchoolStock==32);
     }
     Collection.Harvested[0]=G::MaxMaterialPerType;
     Collection.Fish[0]=G::MaxSessionCatches-1;
     auto P=R::Read(Collection,Banks,0,1u,130);
     assert(P.Valid&&P.ReadyMaterials==14&&P.SchoolStock==1&&P.NextSchoolSeconds<0);
     assert(P.CappedMaterials==1&&P.MaterialSeconds[0]==-1.0&&P.MaterialSeconds[1]==0.0);
     Collection.Fish[0]=G::MaxSessionCatches;
     assert(R::Read(Collection,Banks,0,1u,130).SchoolStock==0);
     Collection.ReadyAt[G::RegionalNode(0,1)]=std::numeric_limits<double>::quiet_NaN();
     const auto DamagedForecast=R::Read(Collection,Banks,0,1u,130);
     assert(DamagedForecast.ReadyMaterials==12&&DamagedForecast.CappedMaterials==1);
     assert(DamagedForecast.MaterialSeconds[1]==-1.0&&DamagedForecast.MaterialSeconds[2]==0.0);
     Collection.ReadyAt[G::RegionalNode(0,2)]=130.001;
     const auto AlmostReady=R::Read(Collection,Banks,0,1u,130);
     assert(AlmostReady.MaterialSeconds[2]>0.0&&AlmostReady.MaterialSeconds[2]<0.01);
     assert(AlmostReady.NextMaterialSeconds==AlmostReady.MaterialSeconds[2]&&AlmostReady.ReadyMaterials==8);
     assert(!R::Read(Collection,Banks,9,511,130).Valid);
     assert(!R::Read(Collection,Banks,0,1,std::numeric_limits<double>::infinity()).Valid);
     for(int H=360;H<=650;++H)for(int I=0;I<9;++I){
      const auto Box=MoonfallRegionalAtlas::Node(I,300,float(H));
      assert(Box.Y+Box.H<float(H)-58.f);
     }
    }
    {
     namespace Guide=MoonfallLegendaryFishingGuide;
     MoonfallFishing::FSchoolStock Banks[10]{};
     for(int T=0;T<540;++T)for(int Species=0;Species<3;++Species){
      int Expected=T;
      while((Expected%180)/60!=Species)++Expected;
      assert(Guide::NextPhaseTime(double(T),Species)==Expected);
      const auto P=Guide::Find(Banks,double(T),0,18,Species);
      assert(P.Province==-1&&P.WaitSeconds==Expected-T);
      assert(MoonfallFishing::SchoolSpecies(P.School)==Species&&P.MatchingStock>0);
     }
     assert(Guide::Find(Banks,0,511u,17,0).Province==-2);
     assert(Guide::Find(Banks,0,1u,18,0,0).Province==0);
     assert(Guide::Find(Banks,0,0u,18,0,0).Province==-1);
     for(int I=0;I<MoonfallFishing::SchoolCount;++I){
      Banks[0].Used[I]=MoonfallFishing::SchoolCapacity;
      Banks[0].RecoverAt[I]=75;
     }
     assert(Guide::Find(Banks,0,0,18,0).WaitSeconds==180);
     assert(Guide::Find(Banks,0,0,18,1).WaitSeconds==75);
     assert(Guide::Find(Banks,0,1,18,0).Province==0);
     for(int I=0;I<MoonfallFishing::SchoolCount;++I)Banks[0].RecoverAt[I]=-1;
     assert(Guide::Find(Banks,0,0,18,0).Province==-2);
     assert(Guide::NextPhaseTime(std::numeric_limits<double>::infinity(),0)<0);
    }
    {
     namespace RD=MoonfallRegionalDiscovery;
     unsigned Missing[MoonfallNorth::ZoneCount]{};
     for(unsigned A=0;A<8;++A)for(unsigned B=0;B<8;++B)
      for(unsigned S=0;S<16;++S)for(unsigned T=0;T<16;++T){
       const unsigned V=(A&1u)|((B&1u)<<1);
       const unsigned C=((A>>1)&1u)|(B&2u);
       const unsigned H=((A>>2)&1u)|((B>>1)&2u);
       Missing[0]=S<<1;Missing[1]=T<<1;
       const auto Plan=RD::PlanDelivery(V,C,H,RD::Mask&~3u,Missing);
       const int X=RD::BitCount(7u&~A)+RD::BitCount(S);
       const int Y=RD::BitCount(7u&~B)+RD::BitCount(T);
       const int Expected=Y<X||(Y==X&&RD::BitCount(B)>RD::BitCount(A))?1:0;
       assert(Plan.Province==Expected);
       assert(Plan.Steps==(Expected?Y:X));
       assert(Plan.Ready()==(Plan.Steps==0));
       assert(Plan.MissingMilestones==(7u&~(Expected?B:A)));
       assert(Plan.MissingSupplies==((Expected?T:S)<<1));
      }
     assert(RD::PlanDelivery(0,0,0,RD::Mask,Missing).Province==-1);
     assert(RD::PlanDelivery(RD::Mask+1u,0,0,0,Missing).Province==-1);
     Missing[0]=32u;assert(RD::PlanDelivery(0,0,0,RD::Mask&~1u,Missing).Province==-1);
    }
    assert(MoonfallRegionalAtlas::Node(0,std::numeric_limits<float>::quiet_NaN(),600).W==0);
    // Catch stock and bait are one transaction, including legendary records.
    {
     namespace O=MoonfallOceanCrafting;
     MoonfallOceanGathering::FCollection FishStock{};
     O::FWorkshop FishingWorkshop{};
     assert(!O::LandFish(FishingWorkshop,FishStock,0,0,0,true,0,true));
     assert(FishStock.Catches()==0&&FishStock.Legendaries()==0);
     FishingWorkshop.Bait=2;
     assert(!O::LandFish(FishingWorkshop,FishStock,3,0,0,true,0,true));
     assert(FishingWorkshop.Bait==2&&FishStock.Catches()==0);
     assert(O::LandFish(FishingWorkshop,FishStock,0,0,0,true,0,true));
     assert(FishingWorkshop.Bait==1&&FishStock.Catches()==1&&FishStock.Legendaries()==1);
     assert(O::LandFish(FishingWorkshop,FishStock,0,0,0,false,-1,false));
     assert(FishingWorkshop.Bait==1&&FishStock.Catches()==2);
     FishingWorkshop.FishSpent[0]=3;
     assert(!O::LandFish(FishingWorkshop,FishStock,0,0,0,false,-1,true));
     assert(FishingWorkshop.Bait==1&&FishStock.Catches()==2);
     FishingWorkshop.FishSpent[0]=0;
     FishingWorkshop.Bait=O::BaitCapacity+1;
     assert(!O::LandFish(FishingWorkshop,FishStock,0,0,0,false,-1,false));
     assert(FishStock.Catches()==2);
     FishingWorkshop.Bait=0;
     assert(O::LandFish(FishingWorkshop,FishStock,0,0,0,false,-1,false));
     assert(FishStock.Catches()==3&&FishingWorkshop.Bait==0);
    }
    return 0;
}
