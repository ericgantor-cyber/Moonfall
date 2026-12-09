"""UE5-only, engine-free policy and source contracts for native sword combat."""
import pathlib
import shutil
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
GAME = ROOT / "MoonfallUnreal"
SRC = GAME / "Source" / "MoonfallUnreal"


class UnrealOmniattackTests(unittest.TestCase):
    def test_four_angle_policy_compiles_and_cycles_without_repeats(self):
        compiler = shutil.which("g++") or shutil.which("clang++")
        if compiler is None:
            self.skipTest("C++17 compiler not installed in this environment")
        cpp = r"""
#include "MoonfallOmniattack.h"
#include <array>
int main() {
 for (unsigned seed=0; seed<16; ++seed) {
  MoonfallOmniattack::FFlow flow;
  int previous=-1;
  for (int cycle=0; cycle<32; ++cycle) {
   std::array<int, 4> seen = {0,0,0,0};
   for (int step=0; step<4; ++step) {
    const int angle = MoonfallOmniattack::Next(flow, seed*7u+cycle*3u+step);
    if (angle<0 || angle>=4 || angle==previous) return 1;
    seen[angle]++;
    previous=angle;
    if (flow.Step!=step+1) return 2;
   }
   for (int count:seen) if (count!=1) return 3;
  }
  MoonfallOmniattack::Reset(flow);
  if (flow.Last!=-1 || flow.Remaining!=0x0f || flow.Step!=0) return 4;
 }
 // Exercise every possible bag state and all twelve rolls. Each legal
 // choice has exactly the same probability, including three-way choices.
 for (unsigned mask=1; mask<16; ++mask) {
  for (int last=-1; last<4; ++last) {
   int counts[4]={0,0,0,0};
   for (int roll=0; roll<MoonfallOmniattack::FairRollCount; ++roll) {
    MoonfallOmniattack::FFlow flow;
    flow.Remaining=static_cast<std::uint8_t>(mask); flow.Last=last;
    const int angle=MoonfallOmniattack::Next(flow,roll);
    if (angle<0 || angle>=4 || !(mask&(1u<<angle))) return 5;
    if (mask==15 && angle==last) return 6;
    ++counts[angle];
   }
   int common=0;
   for (int count:counts) {
    if (count && common && count!=common) return 7;
    if (count) common=count;
   }
  }
 }
 using MoonfallOmniattack::CleaveYaw;
 using MoonfallOmniattack::CleaveDamageScale;
 for(int angle=-1;angle<=4;++angle){
  int samples=0;float total=0;
  for(int slot=0;slot<MoonfallOmniattack::CleaveSlots;++slot){
   const float yaw=CleaveYaw(angle,slot);
   if(yaw!=0.f)++samples;
   if(yaw<-55.f||yaw>55.f)return 30;
   total+=CleaveDamageScale(angle,slot);
  }
  if(samples!=MoonfallOmniattack::CleaveTargetCap(angle)||total>1.201f)return 31;
 }
 if(CleaveYaw(0,0)!=0.f||CleaveYaw(1,0)!=25.f||CleaveYaw(1,1)!=50.f||
    CleaveYaw(2,0)!=-25.f||CleaveYaw(2,1)!=25.f||CleaveYaw(2,2)!=-55.f||
    CleaveYaw(2,3)!=55.f||CleaveYaw(3,1)!=-50.f||CleaveYaw(2,4)!=0.f||
    CleaveDamageScale(1,0)!=0.55f||CleaveDamageScale(1,1)!=0.30f||
    CleaveDamageScale(2,2)!=0.20f||CleaveDamageScale(2,4)!=0.f)return 32;
 // Crowd context is bounded, rejects rear/invalid candidates and never
 // changes the legal bag or guard precedence.
 using namespace MoonfallOmniattack;
 FCrowd crowd;
 crowd.Add(-1.f,0.f);crowd.Add(std::nanf(""),1.f);
 if(CrowdPreference(crowd)!=-1)return 33;
 crowd.Add(0.9f,0.4f);
 if(CrowdPreference(crowd)!=-1)return 34;
 crowd.Add(0.9f,0.f);
 if(CrowdPreference(crowd)!=1)return 35;
 crowd.Add(0.8f,-0.4f);
 if(CrowdPreference(crowd)!=2)return 36;
 for(int i=0;i<20;++i)crowd.Add(0.8f,-0.4f);
 if(crowd.Left!=2u)return 37;
 FCrowd left;left.Add(0.8f,-0.4f);left.Add(0.8f,-0.5f);
 if(CrowdPreference(left)!=3)return 38;
 for(int i=-1;i<14;++i){
  if(ComboFinisher(i,false)||ComboFinisher(i,true)!=(i==3||i==7||i==11))return 39;
 }
 if(CleaveFinisherScale(false)!=1.f||CleaveFinisherScale(true)!=1.1f||
    CleavePostureRate(true)!=0.75f||CleavePostureRate(false)!=0.5f)return 40;
 if(ChainBlendTime(0.f,false)!=0.06f||ChainBlendTime(std::nanf(""),true)!=0.06f||
    ChainBlendTime(0.01f,false)!=0.04f||ChainBlendTime(5.f,true)!=0.12f||
    !(ChainBlendTime(0.4f,true)>ChainBlendTime(0.4f,false)))return 41;
 if(ReactionDuration(-1,false,false)!=0.f||ReactionDuration(4,false,true)!=0.f||
    ReactionDuration(0,false,false)!=0.24f||ReactionDuration(1,false,false)!=0.22f||
    ReactionDuration(2,true,true)!=0.23f||ReactionDuration(3,true,false)!=0.22f||
    *ReactionCue(-1)||!*ReactionCue(0)||!*ReactionCue(3))return 42;
 FWeaponStyleChoice styleChoice;
 if(styleChoice.Resolve()!=0)return 46;
 styleChoice.Offer(1);styleChoice.Offer(1);
 if(styleChoice.Resolve()!=1)return 47;
 styleChoice.Offer(2);styleChoice.Offer(1);
 if(styleChoice.Resolve()!=0||!styleChoice.Conflicted)return 48;
 FWeaponStyleChoice badChoice;badChoice.Offer(99);badChoice.Offer(3);
 if(badChoice.Resolve()!=0)return 49;
 for(int tier=1;tier<=25;++tier){
  if(!(ShieldMitigation(4,tier)>ShieldMitigation(3,tier)&&ShieldMitigation(3,tier)>ShieldMitigation(1,tier)&&
       ShieldMitigation(1,tier)>ShieldMitigation(2,tier))||ShieldMitigation(4,tier)>0.065f)return 50;
 }
 if(ShieldMitigation(0,25)!=0.f||ShieldMitigation(5,25)!=0.f||
    ShieldMitigation(4,0)!=0.f||ShieldMitigation(4,26)!=0.f)return 51;
 if(!ShieldCompatibleWeapon(0)||ShieldCompatibleWeapon(1)||!ShieldCompatibleWeapon(2)||
    ShieldCompatibleWeapon(3)||ShieldCompatibleWeapon(99))return 52;
 FShieldStyleChoice shieldChoice;
 if(shieldChoice.Resolve()!=0)return 53;
 shieldChoice.Offer(4);shieldChoice.Offer(4);
 if(shieldChoice.Resolve()!=4)return 54;
 shieldChoice.Offer(0);
 if(shieldChoice.Resolve()!=0||!shieldChoice.Conflicted)return 55;
 if(!ContactStillLocal(0.0)||!ContactStillLocal(625.0)||ContactStillLocal(625.01)||
    ContactStillLocal(-1.0)||ContactStillLocal(INFINITY)||ContactStillLocal(NAN))return 56;
 using MoonfallOmniattack::Profile;
 // Style zero and malformed bindings preserve the established sword.
 for(int angle=0;angle<4;++angle){
  const auto base=Profile(angle);
  const auto balanced=StyledProfile(angle,0),badStyle=StyledProfile(angle,99);
  if(balanced.DamageScale!=base.DamageScale||balanced.RecoveryScale!=base.RecoveryScale||
     balanced.RangeScale!=base.RangeScale||balanced.Radius!=base.Radius||
     balanced.PostureScale!=base.PostureScale||badStyle.DamageScale!=base.DamageScale)return 43;
  const auto heavy=StyledProfile(angle,1),duelist=StyledProfile(angle,2),daggers=StyledProfile(angle,3);
  if(!(heavy.DamageScale>base.DamageScale&&heavy.RecoveryScale>base.RecoveryScale&&
       heavy.Radius>base.Radius&&heavy.PostureScale>base.PostureScale&&
       daggers.RecoveryScale<duelist.RecoveryScale&&duelist.RecoveryScale<base.RecoveryScale&&
       daggers.RangeScale<base.RangeScale&&daggers.DamageScale<base.DamageScale))return 44;
 }
 if(WeaponStyle(1).Cleave<=1.f||WeaponStyle(3).Cleave>=1.f||
    WeaponStyle(-1).Cleave!=1.f||WeaponStyle(99).Cleave!=1.f)return 45;
 for(int angle=0;angle<4;++angle) {
  const auto& p=Profile(angle);
  if (!p.Name || p.DamageScale<0.90f || p.DamageScale>1.20f
      || p.RecoveryScale<0.85f || p.RecoveryScale>1.15f
      || p.RangeScale<0.85f || p.RangeScale>1.15f
      || p.Radius<30.f || p.Radius>80.f
      || p.PostureScale<0.10f || p.PostureScale>0.50f) return 8;
 }
 if (!(Profile(0).DamageScale>Profile(1).DamageScale
       && Profile(2).PostureScale>Profile(0).PostureScale
       && Profile(2).Radius>Profile(1).Radius
       && Profile(3).RangeScale>Profile(1).RangeScale
       && Profile(3).RecoveryScale<Profile(0).RecoveryScale)) return 9;
 if (&Profile(-1)!=&Profile(1) || &Profile(4)!=&Profile(1)) return 10;
 MoonfallOmniattack::FFlow bad;bad.Remaining=0xf0;bad.Step=99;bad.Last=99;
 if(MoonfallOmniattack::Next(bad,0)!=0 || bad.Step!=1 || bad.Remaining!=14) return 11;
 // Guard avoidance retains every angle and does not repeat across cycles.
 for (int guard=0; guard<4; ++guard) {
  for (unsigned seed=0; seed<12; ++seed) {
   MoonfallOmniattack::FFlow flow;
   unsigned seen=0;
   int previous=-1;
   for (int i=0;i<32;++i) {
    if (i%4==0) seen=0;
    const int angle=MoonfallOmniattack::Next(flow,seed+i,guard);
    if (angle==previous || (seen & (1u<<angle))) return 12;
    if (i%4<3 && angle==guard) return 13;
    seen |= 1u<<angle; previous=angle;
    if (i%4==3 && seen!=15) return 14;
   }
  }
  if (MoonfallOmniattack::AnticipatedGuard(guard)!=(guard+2)%4) return 15;
  for (int angle=0;angle<4;++angle) {
   if (MoonfallOmniattack::GuardDamageScale(angle,guard,false)!=(angle==guard?0.65f:1.f)) return 16;
   if (MoonfallOmniattack::GuardDamageScale(angle,guard,true)!=1.f) return 17;
  }
 }
 // Reach estimates favor feasible unused angles, including guarded ones
 // if they are the only likely contact. Empty estimates leave flow unchanged.
 using MoonfallOmniattack::ReachMask;
 if(ReachMask(200,0,0,20)!=15 || ReachMask(200,269,0,0)!=2u ||
    ReachMask(200,100,70.f*70.f,0)!=6u || ReachMask(200,100,0,-1)!=0 ||
    ReachMask(200,-1,0,20)!=0 || ReachMask(200,100,-1,20)!=0 ||
    ReachMask(200,100,std::nanf(""),20)!=0) return 26;
 // Elevation uses the actual dry-land sweep origin and target cylinder.
 if(ReachMask(200,100,0,20,100,50)!=6u ||
    ReachMask(200,100,0,20,-100,50)!=6u ||
    ReachMask(200,100,0,20,200,50)!=0 ||
    ReachMask(200,100,0,20,50,50)!=15u ||
    ReachMask(200,100,0,20,0,-1)!=0 ||
    ReachMask(200,100,0,20,std::nanf(""),50)!=0 ||
    ReachMask(200,100,79.f*79.f,20,100,50)!=4u ||
    ReachMask(200,100,80.f*80.f,20,100,50)!=0) return 29;
 for(unsigned mask=0;mask<16;++mask)for(int guard=-1;guard<4;++guard){
  MoonfallOmniattack::FFlow flow;
  int last=-1;
  for(int cycle=0;cycle<8;++cycle){
   unsigned seen=0;
   for(int step=0;step<4;++step){
    unsigned legal=flow.Remaining?flow.Remaining:15u;
    if(legal==15u&&last>=0)legal&=~(1u<<last);
    if(legal&mask)legal&=mask;
    if(guard>=0&&(legal&~(1u<<guard)))legal&=~(1u<<guard);
    const int angle=MoonfallOmniattack::Next(flow,cycle+step,guard,2,mask);
    if(angle<0||angle>3||angle==last||!(legal&(1u<<angle))||(seen&(1u<<angle)))return 27;
    seen|=1u<<angle;last=angle;
   }
   if(seen!=15)return 28;
  }
 }
 // Crowd fallback never overrides known prior-target geometry. All legal
 // bitmasks, including invalid high bits, retain four-angle variety.
 for(unsigned prior=0;prior<32;++prior)for(unsigned crowdMask=0;crowdMask<32;++crowdMask){
  const unsigned expected=(prior&15u)?prior&15u:crowdMask&15u;
  if(ContextReachMask(prior,crowdMask)!=expected)return 57;
  FFlow flow;
  int last=-1;
  for(int cycle=0;cycle<4;++cycle){
   unsigned seen=0;
   for(int step=0;step<4;++step){
    unsigned allowed=flow.Remaining?flow.Remaining:15u;
    if(allowed==15u&&last>=0)allowed&=~(1u<<last);
    if(allowed&expected)allowed&=expected;
    const int angle=Next(flow,cycle+step,-1,-1,ContextReachMask(prior,crowdMask));
    if(angle==last||!(allowed&(1u<<angle))||(seen&(1u<<angle)))return 58;
    seen|=1u<<angle;last=angle;
   }
   if(seen!=15u)return 59;
  }
 }
 // Context priority remains subordinate to guard avoidance and flow variety.
 using MoonfallOmniattack::PreferredAngle;
 if(PreferredAngle(74,100,false,false)!=-1 || PreferredAngle(75,100,false,false)!=2 ||
    PreferredAngle(100,100,true,false)!=0 || PreferredAngle(0,100,false,true)!=0 ||
    PreferredAngle(100,0,false,false)!=-1 || PreferredAngle(101,100,false,false)!=-1 ||
    PreferredAngle(std::nanf(""),100,false,false)!=-1) return 22;
 for(int guard=-1;guard<4;++guard) for(int prefer=-1;prefer<4;++prefer)
  for(unsigned seed=0;seed<12;++seed){
   MoonfallOmniattack::FFlow flow;
   int previous=-1;
   for(int cycle=0;cycle<8;++cycle){
    unsigned seen=0;
    for(int step=0;step<4;++step){
     unsigned eligible=flow.Remaining?flow.Remaining:15u;
     if(eligible==15u&&previous>=0)eligible&=~(1u<<previous);
     if(guard>=0&&(eligible&~(1u<<guard)))eligible&=~(1u<<guard);
     const int angle=MoonfallOmniattack::Next(flow,seed+step,guard,prefer);
     if(angle<0||angle>3||angle==previous||!(eligible&(1u<<angle))||(seen&(1u<<angle)))return 23;
     if(prefer>=0&&(eligible&(1u<<prefer))&&angle!=prefer)return 24;
     seen|=1u<<angle;previous=angle;
    }
    if(seen!=15)return 25;
   }
  }
 // Guard anticipation decays with posture and cannot immediately rearm on riposte.
 for(int i=0;i<=100;++i){
  const float window=GuardRecoveryWindow(static_cast<float>(i),100.f,false);
  if(window<0.7999f||window>1.6001f||GuardRecoveryWindow(static_cast<float>(i),100.f,true)!=0.f)return 77;
  if(i>0&&window>=GuardRecoveryWindow(static_cast<float>(i-1),100.f,false))return 78;
 }
 for(int angle=-1;angle<=4;++angle)for(int guard=-1;guard<=4;++guard)
  for(bool riposte:{false,true})for(bool armed:{false,true}){
   const float mitigation=GuardDamageScale(angle,guard,riposte);
   const float expected=armed&&!riposte&&angle==guard?(angle==0?1.25f:angle==2?1.15f:1.f):1.f;
   if(GuardPostureScale(angle,mitigation,armed)!=expected)return 80;
  }
 if(GuardPostureScale(0,NAN,true)!=1.f||GuardPostureScale(2,INFINITY,true)!=1.f)return 81;
 // The HUD and combat read the same live guard state at exact boundaries.
 for(int angle=-1;angle<=4;++angle)for(double dot:{-1.,0.,0.499,0.5,1.,1.01})
  for(float now:{0.f,1.f,1.5f,2.f,2.1f}){
   const int expected=angle>=0&&angle<4&&dot>=0.5&&dot<=1.0001&&now>=1.f&&now<2.f?angle:-1;
   if(ActiveGuard(angle,now,2.f,1.f,dot)!=expected)return 82;
  }
 if(ActiveGuard(0,NAN,2.f,0.f,1.)!=-1||ActiveGuard(0,1.f,INFINITY,0.f,1.)!=-1||
    ActiveGuard(0,1.f,2.f,NAN,1.)!=-1||ActiveGuard(0,1.f,2.f,0.f,NAN)!=-1)return 83;
 if(GuardRecoveryWindow(-1.f,100.f,false)!=0.f||
    GuardRecoveryWindow(101.f,100.f,false)!=0.f||
    GuardRecoveryWindow(0.f,0.f,false)!=0.f||
    GuardRecoveryWindow(NAN,100.f,false)!=0.f||
    GuardRecoveryWindow(0.f,INFINITY,false)!=0.f)return 79;
 if(MoonfallOmniattack::AnticipatedGuard(-1)!=-1 ||
    MoonfallOmniattack::GuardDamageScale(-1,-1,false)!=1.f) return 18;
 for(int pattern=0;pattern<4;++pattern) {
  const int angle=MoonfallOmniattack::EnemyAngle(pattern);
  if(!MoonfallOmniattack::ValidAngle(angle) || !*MoonfallOmniattack::GuardName(angle)) return 19;
  const float cost=MoonfallOmniattack::GuardCostScale(angle);
  if(cost<1.f || cost>1.15f) return 20;
 }
 if(MoonfallOmniattack::EnemyAngle(-1)!=-1 || MoonfallOmniattack::EnemyAngle(4)!=-1
    || MoonfallOmniattack::GuardCostScale(-1)!=1.f
    || MoonfallOmniattack::GuardCostScale(0)<=MoonfallOmniattack::GuardCostScale(1)) return 21;
 using MoonfallOmniattack::SpellExecutionStyle;
 using MoonfallOmniattack::SpellExecutionImpactProfile;
 for(int School=-2;School<=7;++School){
  const bool Valid=School>=0&&School<=5&&School!=3;
  const int Style=SpellExecutionStyle(School,false);
  if(Valid!=(Style>=1&&Style<=5))return 71;
  if(SpellExecutionStyle(School,true)!=(Valid?5:0))return 72;
  const auto P=SpellExecutionImpactProfile(School,false);
  const auto S=SpellExecutionImpactProfile(School,true);
  if(P.Length!=0.f||P.Thickness!=0.f||P.Secondary!=0.f)return 73;
  if(Valid){if(!(P.Light>0.f&&P.Light<=1.2f&&S.Light<P.Light&&S.Light>0.f&&P.Radius>0.f&&P.Radius<=1.2f))return 74;}
  else if(P.Light!=0.f||S.Light!=0.f)return 75;
 }
 if(SpellExecutionStyle(0,false)==SpellExecutionStyle(1,false)||SpellExecutionImpactProfile(0,false).R<=SpellExecutionImpactProfile(0,false).B)return 76;
 return 0;
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            source = pathlib.Path(tmp) / "omni.cpp"
            binary = pathlib.Path(tmp) / "omni"
            source.write_text(cpp, encoding="utf-8")
            subprocess.run([compiler, "-std=c++17", "-Wall", "-Wextra",
                            "-Werror", "-I", str(SRC), str(source), "-o",
                            str(binary)], check=True, capture_output=True, text=True)
            subprocess.run([str(binary)], check=True, capture_output=True, text=True)

    def test_sword_cleave_is_bounded_and_resident_safe(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        trace = hero.split("bool TraceSwordCleave(", 1)[1].split(
            "void AMoonfallHeroPawn::MeleeAttack()", 1)[0]
        self.assertEqual(trace.count("SweepSingleByChannel("), 1)
        self.assertIn("ECC_Visibility", trace)
        self.assertIn("Cast<AMoonfallEnemy>(Out.Hit.GetActor())", trace)
        self.assertNotIn("AMoonfallWorldNPC", trace)
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        for token in ("Tier>0.f&&!bWaterSwimming&&!bDirectResident",
                      "Slot<MoonfallOmniattack::CleaveSlots", "CleaveContacts.ContainsByPredicate(",
                      "if(!bLivingTarget&&CleaveContacts.Num()>0)", "CleaveContacts.RemoveAt(0)"):
            self.assertIn(token, melee)
        self.assertLess(melee.index("TraceSwordCleave(GetWorld()"), melee.index("Anim->Montage_PlayWithBlendIn("))
        cleave = melee.split("// Resolve the captured contacts", 1)[1].split(
            "if (bConnected) ApplyConfirmedLeech(Dealt);", 1)[0]
        for token in ("SecondaryIndex>=MoonfallOmniattack::CleaveTargetCap", "Extra==Enemy",
                      "Contact.Target.Get()", "Extra->Health<=0.f",
                      "Damage/(HitComboMultiplier*GuardScale*CounterMultiplier)",
                      "ReadSwordGuard(Extra),false", "Extra->TakeMeleeDamage(",
                      "SideDealt*Attack.PostureScale*MoonfallOmniattack::CleavePostureRate(bCleaveFinisher)",
                      "GuardPostureScale(ResolvedSwordAngle,SideGuardScale,Tier>0.f&&!bCommittedWater)", "OnMeleeImpact(",
                      "FVector::DistSquared(ExtraPosition,Contact.CapturedPosition)", "if(!CanResolveCommittedSwing())break;"):
            self.assertIn(token, cleave)
        for token in ("ApplyConfirmedLeech(", "OnSuccessfulHitCombo(",
                      "CommitResidentCombatDamage(", "AddIgnoredActor(", "TraceSwordCleave("):
            self.assertNotIn(token, cleave)

    def test_crowd_selection_and_finishers_use_committed_sword_pipeline(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertEqual(melee.count("OverlapMultiByObjectType("), 1)
        self.assertLess(melee.index("if (Stamina < Cost) return;"),
                        melee.index("OverlapMultiByObjectType("))
        self.assertIn("const unsigned CandidateMask=MoonfallOmniattack::ReachMask(", melee)
        self.assertIn("CrowdReachable|=CandidateMask;", melee)
        self.assertIn("ContextReachMask(ReachableAngles,CrowdReachable)", melee)
        self.assertIn("if(ReachableAngles==0&&(CrowdReachable!=15u||ForwardDot>=0.5f))", melee)
        self.assertIn("if(!bWaterSwimming&&ReachableAngles==0u)AvoidAngle=-1;", melee)
        self.assertIn("if((bWaterSwimming||ReachableAngles!=0u)&&Delta.SizeSquared()", melee)
        self.assertIn("ForwardDot>=0.5f&&CandidateMask!=0u", melee)
        self.assertIn("ReachableAngles==0u&&Crowd.Left+Crowd.Center+Crowd.Right==1u&&IsValid(OpeningTarget)", melee)
        self.assertIn("ReachableAngles=OpeningMask;", melee)
        self.assertIn("AvoidAngle=ReadSwordGuard(OpeningTarget);", melee)
        self.assertIn("PreferredAngle(OpeningTarget->Posture,OpeningTarget->MaxPosture,bExposed,false)", melee)
        self.assertIn("if(PreferAngle<0)PreferAngle=MoonfallOmniattack::CrowdPreference(Crowd);", melee)
        self.assertLess(melee.index("PreferAngle=MoonfallOmniattack::CrowdPreference(Crowd);"),
                        melee.index("MoonfallOmniattack::Next("))
        for token in ("Tier>0.f&&!bWaterSwimming&&!bCounterReady&&PreferAngle<0",
                      "Seen.Contains(Target)", "Target->Health<=0.f",
                      "ComboFinisher(IncomingStage,bConnected)",
                      "CleaveFinisherScale(bCleaveFinisher)",
                      "CleavePostureRate(bCleaveFinisher)"):
            self.assertIn(token, melee)
        self.assertLess(melee.index("const bool bConnected = Dealt > 0.f;"),
                        melee.index("ComboFinisher(IncomingStage,bConnected)"))

    def test_directional_reactions_only_follow_confirmed_damage(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        enemy = (SRC / "MoonfallEnemy.cpp").read_text()
        reaction = enemy.split("void AMoonfallEnemy::NotifySwordHitReaction(", 1)[1].split(
            "void AMoonfallEnemy::TakeMeleeDamage(", 1)[0]
        for token in ("AppliedDamage<=0.f", "Health<=0.f", "NextSwordReactionAt=Now+0.55f",
                      "!bBoss&&!bElite", "Now>=PostureBrokenUntil", "bReduceMotion||GetNetMode()==NM_DedicatedServer",
                      "HasPresentationCue(Cue)", "PlayPresentationCue(Cue)"):
            self.assertIn(token, reaction)
        for token in ("TakeSpellDamage(", "SetActorLocation(", "NextAttackAt", "WindupEndsAt"):
            self.assertNotIn(token, reaction)
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertLess(melee.index("if(SideDealt<=0.f)continue;"),
                        melee.index("Extra->NotifySwordHitReaction("))
        self.assertLess(melee.index("const bool bConnected = Dealt > 0.f;"),
                        melee.index("ReactionTarget->NotifySwordHitReaction("))
        self.assertIn("PrimaryReactionTarget.Get()", melee)

    def test_weapon_moveset_binding_is_explicit_and_validated(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        header = (SRC / "MoonfallHeroPawn.h").read_text()
        binding = hero.split("EMoonfallWeaponMoveset AMoonfallHeroPawn::GetEquippedWeaponMoveset()", 1)[1].split(
            "void AMoonfallHeroPawn::MeleeAttack()", 1)[0]
        self.assertIn("GetEquipmentSlotCode(0)", binding)
        self.assertIn("WeaponMovesets.Find(Code)", binding)
        self.assertIn("static_cast<uint8>(*Style)>=MoonfallOmniattack::WeaponStyleCount", binding)
        self.assertIn("if(!DecodeEquippedItem(Code,0,Trait,Rarity,Tier))", binding)
        self.assertIn("if(Choice.Conflicted)return EMoonfallWeaponMoveset::BalancedSword;", binding)
        policy = (SRC / "MoonfallOmniattack.h").read_text()
        self.assertIn("WeaponStyleCount=8;", policy)
        self.assertIn("if(Style<0||Style>=WeaponStyleCount){Conflicted=true;return;}", policy)
        self.assertIn("TMap<int32,EMoonfallWeaponMoveset> WeaponMovesets", header)
        self.assertIn("TArray<FMoonfallWeaponProgressionMoveset> WeaponProgressionMovesets", header)
        self.assertIn("WeaponProgressionMovesets.Num()>64", binding)
        self.assertIn("MatchesEquipmentVisualCode(0,Binding.FirstItemCode,Binding.LastItemCode,Code)", binding)
        self.assertIn("Choice.Offer(static_cast<int32>(Binding.Moveset))", binding)
        self.assertLess(binding.index("return *Style;"), binding.index("for(const auto& Binding:"))
        self.assertIn("Choice.Resolve()", binding)
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertIn("GetEquippedWeaponMoveset()", melee)
        self.assertIn("StyledProfile(CurrentSwordAngle,WeaponStyleIndex)", melee)
        self.assertIn("TargetHalfHeight,WeaponStyleIndex)", melee)
        self.assertIn("WeaponStyle(WeaponStyleIndex).Cleave", melee)

    def test_weapon_swap_resets_chain_without_bypassing_recovery(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        reset = melee.split("if(LastSwingWeaponCode!=SwingWeaponCode||LastSwingWeaponStyle!=WeaponStyleIndex\n     ||LastSwingWeaponInstance!=SwingWeaponInstance){", 1)[1].split("}", 1)[0]
        for token in ("MoonfallOmniattack::Reset(SwordFlow)", "ResetMeleeHitCombo()",
                      "LastSwingWeaponCode=SwingWeaponCode", "LastSwingWeaponStyle=WeaponStyleIndex", "LastSwingWeaponInstance=SwingWeaponInstance"):
            self.assertIn(token, reset)
        self.assertNotIn("NextMeleeAttackAt", reset)
        self.assertLess(melee.index("if (Stamina < Cost) return;"),
                        melee.index("if(LastSwingWeaponCode!=SwingWeaponCode"))
        self.assertIn("Hero->IsSwordFlowForEquippedWeapon()", hud)
        self.assertIn("MoonfallOmniattack::WeaponStyle(WeaponStyleIndex).Name", hud)
        self.assertIn('TEXT("UNARMED")', hud)

    def test_weapon_montages_are_optional_and_preserve_legacy_fallback(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        header = (SRC / "MoonfallHeroPawn.h").read_text()
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertIn("TMap<EMoonfallWeaponMoveset,FMoonfallWeaponMontageSet> WeaponMontageSets", header)
        anim = melee.split("if (!bReduceMotion && GetMesh())", 1)[1].split(
            "if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()) return;", 1)[0]
        for token in ("Tier>0.f&&!bCommittedWater?WeaponMontageSets.Find", "AngleMontages.Num()<=4",
                      "FinisherAngleMontages.Num()<=4",
                      "bNextSameTarget&&MoonfallOmniattack::ComboFinisher(NextSwingStage-1,true)",
                      "WeaponMontages->AngleMontages.ContainsByPredicate",
                      "WeaponMontages->FinisherAngleMontages.ContainsByPredicate"):
            self.assertIn(token, anim)
        order = ("WeaponMontages->FinisherAngleMontages[CurrentSwordAngle].Get()",
                 "WeaponMontages->AngleMontages[CurrentSwordAngle].Get()",
                 "SwordAngleMontages[CurrentSwordAngle].Get()",
                 "ComboMontages[NextSwingStage - 1].Get()")
        self.assertEqual(sorted(anim.index(token) for token in order),
                         [anim.index(token) for token in order])
        self.assertEqual(anim.count("Anim->Montage_PlayWithBlendIn("), 1)
        self.assertEqual(anim.count("Anim->Montage_Play(Montage, MeleeRate);"), 1)

    def test_shield_protection_uses_only_explicit_valid_offhand(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        header = (SRC / "MoonfallHeroPawn.h").read_text()
        binding = hero.split("EMoonfallShieldStyle AMoonfallHeroPawn::GetEquippedShieldStyle()", 1)[1].split(
            "EMoonfallWeaponMoveset AMoonfallHeroPawn::GetEquippedWeaponMoveset()", 1)[0]
        for token in ("EFullSlot::OffHand", "Slot>=MoonfallEquipmentLayout::ActiveSlotCount",
                      "GetEquipmentSlotCode(Slot)", "ShieldStyles.Find(Code)"):
            self.assertIn(token, binding)
        self.assertIn("TMap<int32,EMoonfallShieldStyle> ShieldStyles", header)
        self.assertIn("ShieldProgressionStyles.Num()>64", binding)
        self.assertIn("MatchesEquipmentVisualCode(Slot,Binding.FirstItemCode,Binding.LastItemCode,Code)", binding)
        self.assertIn("ShieldCompatibleWeapon(static_cast<int32>(GetEquippedWeaponMoveset()))", binding)
        self.assertIn("ShieldMitigation(static_cast<int32>(Style)", hero)
        self.assertIn("const float ShieldProtection=bIncludeShield?GetEquippedShieldProtection():0.f;", hero)
        self.assertIn("const float ArmorMitigation=GetEquipmentArmorMitigation();", hero)
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        self.assertIn("Hero->GetEquippedShieldProtection()", hud)
        self.assertIn("Shield +%.1f%%", hud)
        self.assertIn("Shield inactive (weapon)", hud)
        self.assertIn("Shield: armor cap", hud)
        self.assertIn("SheetArmor-Hero->GetEquipmentArmorMitigation(false)", hud)
        self.assertIn("100.f * Hero->GetEquipmentArmorMitigation()", hud)
        self.assertIn("const auto ShieldStyle=Hero->GetEquippedShieldStyle();", hud)
        self.assertIn("const float ShieldProtection=Hero->GetEquippedShieldProtection();", hud)
        attributes = (SRC / "MoonfallAttributes.h").read_text()
        self.assertIn("EquipmentArmorCeiling=0.34f", attributes)
        armor = hero.split("float AMoonfallHeroPawn::GetEquipmentArmorMitigation(bool bIncludeShield) const", 1)[1].split(
            "void AMoonfallHeroPawn::ApplyMoonfallDamage", 1)[0]
        self.assertIn("FMath::Min(MoonfallAttributes::EquipmentArmorCeiling,", armor)
        self.assertIn("MoonfallAttributes::EquipmentArmorCeiling*100.f,*ShieldStatus", hud)
        self.assertIn("GetSetPieceCount(2), HasLegendaryPerk(1), ShieldProtection);", armor)
        self.assertIn("const float SafeShield=Shield>=0.f&&Shield<=0.065f?Shield:0.f;", attributes)
        self.assertIn("LegendaryArmorBonus(Legendary)+SafeShield;", attributes)
        self.assertIn("Raw>EquipmentArmorCeiling?EquipmentArmorCeiling:Raw", attributes)
        self.assertIn("bApplyingDrowningDamage ? Amount", hero)

    def test_melee_contact_transaction_revalidates_after_animation(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertLess(melee.index("CommittedContact(bBlocked?Hit.GetActor():nullptr)"),
                        melee.index("Anim->Montage_PlayWithBlendIn("))
        self.assertLess(melee.index("Anim->Montage_Play(Montage, MeleeRate);"),
                        melee.index("if(!CanResolveCommittedSwing())return;"))
        self.assertLess(melee.index("ContactStillLocal(FVector::DistSquared(CommittedContactPosition"),
                        melee.index("Enemy->TakeMeleeDamage("))
        for token in ("GetEquipmentSlotCode(0)==SwingWeaponCode",
                      "bWaterSwimming==bCommittedWater",
                      "CurrentSwordAngle==CommittedAngle",
                      "!bCharacterProfessionsPageOpen&&!bSpellBookOpen&&!bQuestLogOpen",
                      "if(!CanResolveCommittedSwing())break;",
                      "bConnected&&Tier>0.f&&!bCommittedWater&&CanResolveCommittedSwing()"):
            self.assertIn(token, melee)

    def test_native_melee_has_real_collision_and_no_spell_cast(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        code = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        for required in ("SweepSingleByChannel(", "ECC_Visibility",
                         "FCollisionShape::MakeSphere(", "NextMeleeAttackAt",
                         "MeleeStaminaCost", "SwordFlowStep",
                         "MoonfallOmniattack::Next(", "TakeMeleeDamage(",
                         "ApplyPostureDamage(", "OnMeleeSwing(", "ComboMontages",
                         "LastHitComboTarget"):
            self.assertIn(required, code)
        self.assertNotIn("TryCast(", code)
        pointer = hero.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("void AMoonfallHeroPawn::TalkToNearestNPC()", 1)[0]
        route = pointer.split("if (!bResidentContextOpen) {", 1)[1].split("if (!FocusedResident.IsValid())", 1)[0]
        self.assertIn("PC->bShowMouseCursor&&PC->GetMousePosition(X,Y)", route)
        self.assertLess(route.index("ResolveBagButton(W,H).Hit(X,Y)"), route.index("ToggleInventory();"))
        self.assertLess(route.index("ToggleInventory();"), route.index("RightHandAction();"))
        self.assertIn('Input->BindAction(TEXT("RightHandAction"), IE_Pressed', hero)
        self.assertIn("void AMoonfallHeroPawn::CastLeft()", hero)
        self.assertIn("void AMoonfallHeroPawn::CastRight()", hero)
        enemy = (SRC / "MoonfallEnemy.cpp").read_text()
        self.assertIn("void AMoonfallEnemy::TakeMeleeDamage(float Amount)", enemy)
        self.assertIn("TakeSpellDamage(Amount);", enemy)

    def test_four_angle_profiles_drive_live_combat_and_hud(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        for token in ("FMath::RandHelper(MoonfallOmniattack::FairRollCount)",
                      "MoonfallOmniattack::StyledProfile(CurrentSwordAngle,WeaponStyleIndex)",
                      "MeleeAttackCooldown * Attack.RecoveryScale",
                      "MeleeAttackRange * Attack.RangeScale",
                      "FCollisionShape::MakeSphere(Attack.Radius)",
                      "AngleBonus = Attack.DamageScale",
                      "Dealt * Attack.PostureScale",
                      "SwordAngleMontages.IsValidIndex(CurrentSwordAngle)",
                      "if (!Montage && ComboMontages.IsValidIndex(NextSwingStage - 1))",
                      "TalentMeleeMultiplier"):
            self.assertIn(token, melee)
        self.assertLess(melee.index("if (Stamina < Cost) return;"),
                        melee.index("MoonfallOmniattack::Next("))
        self.assertLess(melee.index("MoonfallOmniattack::Next("),
                        melee.index("NextMeleeAttackAt = Now +"))
        self.assertEqual(melee.count("SweepSingleByChannel("), 1)
        self.assertIn("!Enemy->IsActorBeingDestroyed()", melee)
        self.assertIn("PreferredAngle(Prior->Posture,Prior->MaxPosture,bExposed,bCounterReady)", melee)
        self.assertIn("AvoidAngle, PreferAngle, ReachableAngles);", melee)
        self.assertIn("Prior->GetSimpleCollisionCylinder(TargetRadius,TargetHalfHeight);", melee)
        self.assertIn("ReachMask(MeleeAttackRange,Forward,SideSquared,TargetRadius,", melee)
        self.assertIn("static_cast<float>(Delta.Z-65.f),TargetHalfHeight,WeaponStyleIndex);", melee)
        self.assertIn("if(!bWaterSwimming)", melee)
        self.assertIn("FMath::Square(Reach+50.f)", melee)
        self.assertIn("FMath::IsFinite(Prior->Health) && Prior->Health>0.f", melee)
        self.assertIn("MoonfallOmniattack::Profile(Hero->CurrentSwordAngle)", hud)
        self.assertIn('TEXT("%s | FLOW %d/4")', hud)

    def test_directional_guard_and_shared_riposte(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        for token in ("ReadSwordGuard(Prior)", "ReadSwordGuard(Enemy)",
                      "GuardDamageScale(CurrentSwordAngle", "CounterMultiplier",
                      "GuardPostureScale(ResolvedSwordAngle,GuardScale,Tier>0.f&&!bCommittedWater)",
                      "Target->bBoss", "ActiveGuard(Target->SwordGuardAngle,Now,Target->SwordGuardUntil,",
                      "GuardRecoveryWindow(Target->Posture,Target->MaxPosture,bRiposte)",
                      "Target->SwordGuardUntil=Target->SwordGuardAngle>=0?Now+GuardWindow:-1.f;",
                      "AnticipatedGuard(ResolvedSwordAngle):-1"):
            self.assertIn(token, melee)
        self.assertLess(melee.index("if (bConnected) {"),
                        melee.index("ParryCounterUntil = -1.f;"))
        self.assertLess(melee.index("if (!bLivingTarget || !IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->GetWorld()!=GetWorld()\n     || !Enemy->HasLiveEncounterParent() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {"),
                        melee.index("Enemy->TakeMeleeDamage("))
        self.assertEqual(melee.count("SweepSingleByChannel("), 1)

    def test_guard_readability_uses_existing_posture_strip(self):
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        strip = hud.split("// Show only the nearest engaged non-boss posture target", 1)[1].split(
            "// World-wide quest tracker", 1)[0]
        for token in ("!bShattered && PostureTarget->bElite && !Hero->bWaterSwimming",
                      "PostureTarget->HasLiveEncounterParent()",
                      "ActiveGuard(PostureTarget->SwordGuardAngle,WorldTime,",
                      "else if(MoonfallOmniattack::ValidAngle(ActiveSwordGuard))",
                      "GuardName(ActiveSwordGuard)"):
            self.assertIn(token, strip)
        self.assertNotIn("TActorIterator", strip)
        self.assertEqual(strip.count("ProjectWorldLocationToScreen("), 1)
        self.assertIn("ActiveGuard(Target->SwordGuardAngle,Now,Target->SwordGuardUntil,", hero)

    def test_guard_refresh_uses_final_confirmed_contact_posture(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        refresh = melee.split("const auto RefreshSwordGuard=", 1)[1].split("const bool bEmitSwordImpact", 1)[0]
        for token in ("Target->GetWorld()!=GetWorld()", "!Target->HasLiveEncounterParent()",
                      "Target->Health<=0.f", "!Target->bElite||Target->bBoss",
                      "Now<Target->PostureBrokenUntil", "AnticipatedGuard(ResolvedSwordAngle)"):
            self.assertIn(token, refresh)
        primary = melee.index("RefreshSwordGuard(PrimaryReactionTarget.Get(),bResolvedSwordRiposte);")
        self.assertLess(melee.index("if (bConnected) {"), primary)
        self.assertLess(melee.index("Enemy->RegisterComboMilestone(HitComboStage);"), primary)
        secondary = melee.index("RefreshSwordGuard(Extra,false);")
        self.assertLess(melee.index("if(SideDealt<=0.f)continue;"), secondary)
        self.assertLess(melee.index("Extra->ApplyPostureDamage(SideDealt"), secondary)
        self.assertLess(secondary, melee.index("Extra->NotifySwordHitReaction("))
        self.assertEqual(melee.count("RefreshSwordGuard("), 2)

    def test_posture_break_clears_directional_guard_before_callbacks(self):
        enemy = (SRC / "MoonfallEnemy.cpp").read_text()
        posture = enemy.split("void AMoonfallEnemy::ApplyPostureDamage(", 1)[1].split(
            "void AMoonfallEnemy::RegisterComboMilestone(", 1)[0]
        start = posture.index("PostureBrokenUntil = Now + VulnerabilitySeconds;")
        end = posture.index("CancelDivineSignature();", start)
        self.assertIn("SwordGuardAngle = -1;", posture[start:end])
        self.assertIn("SwordGuardUntil = -1.f;", posture[start:end])

    def test_assisted_directional_defense_uses_existing_pipeline(self):
        enemy = (SRC / "MoonfallEnemy.cpp").read_text()
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        self.assertIn("MoonfallOmniattack::EnemyAngle(Pattern)", enemy)
        self.assertIn("Hero->ApplyDirectionalSwordDamageFromMeasured(EffectiveAttackDamage", enemy)
        directional = hero.split("bool AMoonfallHeroPawn::ApplyDirectionalSwordDamageFrom(", 1)[1].split("bool AMoonfallHeroPawn::ApplyMoonfallDamageFrom(", 1)[0]
        self.assertIn("TGuardValue<int32> AngleGuard(IncomingSwordAngle, MoonfallOmniattack::ValidAngle(Angle) ? Angle : -1);", directional)
        self.assertLess(directional.index("TGuardValue<int32> AngleGuard"), directional.index("return ApplyMoonfallDamageFrom("))
        self.assertIn("const int32 ResolvedSwordAngle = CommittedSwordAngle;", enemy)
        self.assertIn("CommittedSwordAngle = -1;", enemy)
        damage = hero.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1]
        self.assertLess(damage.index("IncomingSwordAngle = -1;"), damage.index("if (Health <= 0.f"))
        self.assertLess(damage.index("IncomingSwordAngle = -1;"), damage.index("OnGuardImpact("))
        self.assertIn("!bIncomingDamageDodgeOnly ? IncomingSwordAngle : -1", damage)
        self.assertIn("HitGuardCost * MoonfallOmniattack::GuardCostScale(GuardAngle)", hero)
        self.assertIn("OnDirectionalGuardImpact(GuardAngle, bPerfectParry)", hero)
        self.assertIn("E->GetDirectionalWindup(WorldTime, HeroLocation)", hud)
        self.assertIn('TEXT("%s STRIKE")', hud)
        self.assertNotIn('TEXT("%s STRIKE | GUARD")', hud)
        self.assertIn("HudRect(FLinearColor(0.35f,0.75f,1.f),TellX+4.f", hud)

    def test_guard_feedback_revalidates_defender_before_followup(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        damage = hero.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1]
        guard = ("if (!IsValid(this) || IsActorBeingDestroyed() || !GetWorld()\n"
                 "      || !FMath::IsFinite(Health) || Health <= 0.f) return;")
        for callback, next_operation in (
            ("OnGuardImpact(ArmoredDamage - DamageAfterGuard, bPerfectParry);", "OnDirectionalGuardImpact("),
            ("OnDirectionalGuardImpact(GuardAngle, bPerfectParry);", "if (Stamina < GuardStaminaCost) BreakGuard();"),
        ):
            self.assertIn(guard, damage.split(callback, 1)[1].split(next_operation, 1)[0])

    def test_damage_revalidates_hero_after_defense_without_companion_cover(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        damage = hero.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)", 1)[1]
        guard = ("if (IsActorBeingDestroyed() || !GetWorld() || !FMath::IsFinite(Health)\n"
                 "     || Health <= 0.f || !FMath::IsFinite(DamageAfterGuard) || DamageAfterGuard < 0.f) return;")
        first = damage.index(guard)
        self.assertLess(damage.index("OnGuardImpact("), first)
        self.assertNotIn("ConsumeLocalCompanionCover(", damage.split("void AMoonfallHeroPawn::CycleGraphicsQuality()", 1)[0])
        self.assertLess(first, damage.index("const float PreviousHealth = Health;"))
        self.assertLess(first, damage.index("Health = FMath::Max(0.f, Health - DamageAfterGuard);"))

    def test_melee_montage_plays_once_before_hit_resolution_even_on_miss(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertIn("bool bLivingTarget", melee)
        self.assertIn("const bool bNextSameTarget", melee)
        self.assertIn("const int32 NextSwingStage", melee)
        self.assertIn("ComboMontages.IsValidIndex(NextSwingStage - 1)", melee)
        self.assertIn("ComboMontages[NextSwingStage - 1].Get()", melee)
        self.assertEqual(melee.count("Anim->Montage_Play(Montage, MeleeRate);"), 1)
        self.assertEqual(melee.count("Anim->Montage_PlayWithBlendIn("), 1)
        self.assertIn("if(bSwordActive&&bNextSameTarget&&NextSwingStage>1)", melee)
        self.assertIn("FAlphaBlendArgs Blend(Montage->BlendIn);", melee)
        self.assertIn("ChainBlendTime(NextMeleeAttackAt-Now,", melee)
        self.assertIn("SwordAngleMontages.ContainsByPredicate", melee)
        self.assertIn("ComboMontages.ContainsByPredicate", melee)
        self.assertLess(melee.index("Anim->Montage_PlayWithBlendIn("),
                        melee.index("Enemy->TakeMeleeDamage("))
        self.assertLess(melee.index("Anim->Montage_Play(Montage, MeleeRate);"),
                        melee.index("if (!bLivingTarget || !IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->GetWorld()!=GetWorld()\n     || !Enemy->HasLiveEncounterParent() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {"))
        self.assertLess(melee.index("Anim->Montage_Play(Montage, MeleeRate);"),
                        melee.index("Enemy->TakeMeleeDamage("))
        self.assertIn("OnMeleeSwing(CurrentSwordAngle, false);", melee)
        self.assertIn("OnMeleeSwing(CurrentSwordAngle, bConnected);", melee)
        # Native sword hits report the right hand, never the left spell hand.
        self.assertIn("OnSuccessfulHitCombo(HitComboStage, false);", melee)
        self.assertNotIn("OnSuccessfulHitCombo(HitComboStage, true);", melee)
        # An accepted miss expends resources and may animate, but does not
        # increment connected-hit combo stages or award posture pressure.
        miss = melee.split("if (!bLivingTarget || !IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->GetWorld()!=GetWorld()\n     || !Enemy->HasLiveEncounterParent() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {", 1)[1].split("\n }", 1)[0]
        self.assertNotIn("HitComboStage =", miss)
        self.assertNotIn("ApplyPostureDamage(", miss)

    def test_melee_combo_power_is_bounded_and_target_specific(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        melee = hero.split("void AMoonfallHeroPawn::MeleeAttack()", 1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()", 1)[0]
        self.assertIn("const bool bNextSameTarget = bLivingTarget && LastHitComboTarget.Get() == Enemy", melee)
        self.assertIn("Now - LastSuccessfulHitAt <= ComboWindow", melee)
        self.assertIn("IncomingStage = bNextSameTarget ? FMath::Clamp(HitComboStage, 0, 12) : 0;", melee)
        self.assertIn("EffectiveIncomingStage = IncomingStage == 12 ? 0 : IncomingStage;", melee)
        self.assertIn("FMath::Clamp(HitComboDamagePerStage, 0.f, 0.12f)", melee)
        self.assertIn("* FMath::Clamp(EffectiveIncomingStage, 0, 3);", melee)
        self.assertIn("* AngleBonus * HitComboMultiplier *", melee)
        self.assertLess(melee.index("if (!bLivingTarget || !IsValid(Enemy) || Enemy->IsActorBeingDestroyed() || Enemy->GetWorld()!=GetWorld()\n     || !Enemy->HasLiveEncounterParent() || !FMath::IsFinite(Enemy->Health) || Enemy->Health <= 0.f) {"),
                        melee.index("const float HitComboMultiplier"))
        self.assertLess(melee.index("const float HitComboMultiplier"),
                        melee.index("Enemy->TakeMeleeDamage("))
        self.assertIn("OnSuccessfulHitCombo(HitComboStage, false);", melee)
        self.assertIn("LastHitComboTarget = Enemy;", melee)

    def test_skyrim_style_primary_uses_equipped_right_hand(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        header = (SRC / "MoonfallHeroPawn.h").read_text()
        action = hero.split("void AMoonfallHeroPawn::RightHandAction()", 1)[1].split(
            "bool AMoonfallHeroPawn::ReadyRightHandSpell", 1)[0]
        self.assertIn("if (bRightHandSpellReadied) CastRight();", action)
        self.assertIn("else MeleeAttack();", action)
        self.assertIn("bool AMoonfallHeroPawn::ReadyRightHandSpell(int32 School)", hero)
        ready_spell = hero.split("bool AMoonfallHeroPawn::ReadyRightHandSpell(int32 School)", 1)[1].split(
            "void AMoonfallHeroPawn::ReadyRightHandWeapon()", 1)[0]
        self.assertIn("School < 0 || School >= 6", ready_spell)
        self.assertIn("RightSpell = School;", ready_spell)
        self.assertIn("bRightHandSpellReadied = true;", ready_spell)
        equip_weapon = hero.split("bool AMoonfallHeroPawn::EquipInventoryItem(", 1)[1].split(
            "bool AMoonfallHeroPawn::", 1)[0]
        self.assertIn("if (bEquipmentCraftInProgress) return false;", equip_weapon)
        self.assertIn("return EquipInventoryItemWithPreviousTier(InventoryIndex, -1);", equip_weapon)
        equip_impl = hero.split("bool AMoonfallHeroPawn::EquipInventoryItemWithPreviousTier(", 1)[1].split("\nnamespace {", 1)[0]
        self.assertIn("if (SlotIndex == 0 && !bEquipmentCraftInProgress) ReadyRightHandWeapon();", equip_impl)
        self.assertLess(equip_impl.index("*EquippedCode = Code;"), equip_impl.index("ReadyRightHandWeapon();"))
        self.assertIn("bool bRightHandSpellReadied = false;", header)
        self.assertIn("OnRightHandLoadoutChanged", header)
        self.assertNotIn("TryCast(", action)

    def test_primary_attack_dispatch_blocks_modals_for_controller_and_mouse(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        action = hero.split("void AMoonfallHeroPawn::RightHandAction()", 1)[1].split(
            "bool AMoonfallHeroPawn::ReadyRightHandSpell", 1)[0]
        for guard in ("!GetWorld()", "Health <= 0.f", "!FMath::IsFinite(Health)",
                      "bOptionsOpen", "bInventoryOpen", "bAtlasOpen",
                      "bResidentContextOpen", "FocusedResident.IsValid()"):
            self.assertIn(guard, action)
        self.assertLess(action.index("FocusedResident.IsValid()"),
                        action.index("if (bRightHandSpellReadied) CastRight();"))
        self.assertIn("else MeleeAttack();", action)
        self.assertIn('Input->BindAction(TEXT("RightHandAction"), IE_Pressed', hero)
        pointer = hero.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("void AMoonfallHeroPawn::TalkToNearestNPC()", 1)[0]
        route = pointer.split("if (!bResidentContextOpen) {", 1)[1].split("if (!FocusedResident.IsValid())", 1)[0]
        self.assertIn("PC->bShowMouseCursor&&PC->GetMousePosition(X,Y)", route)
        self.assertLess(route.index("ResolveBagButton(W,H).Hit(X,Y)"), route.index("ToggleInventory();"))
        self.assertLess(route.index("ToggleInventory();"), route.index("RightHandAction();"))

    def test_explicit_spell_hotkeys_cannot_cast_into_focused_npc(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        cast = hero.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        guard = cast.split("const float Time =", 1)[0]
        for required in ("bOptionsOpen", "bInventoryOpen", "bAtlasOpen",
                         "bResidentContextOpen", "FocusedResident.IsValid()",
                         "Health <= 0.f", "School < 0", "Hand < 0"):
            self.assertIn(required, guard)
        self.assertIn("return false;", guard)
        self.assertLess(cast.index("FocusedResident.IsValid()"),
                        cast.index("GetWorld()->LineTraceSingleByChannel("))
        self.assertIn("TryCast(LeftSpell, 0, 1.f)", hero)
        self.assertIn("TryCast(RightSpell, 1, 1.f)", hero)
        both = hero.split("void AMoonfallHeroPawn::CastBoth()", 1)[1].split(
            "void AMoonfallHeroPawn::RightHandAction()", 1)[0]
        self.assertIn("TryCast(LeftSpell, 0, 2.f)", both)
        self.assertIn("if (bDualCast) LastCastTime[1] = Time;", hero)
        self.assertNotIn("LastCastTime[1] = LastCastTime[0];", both)

    def test_favorites_only_equip_inside_inventory(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        header = (SRC / "MoonfallHeroPawn.h").read_text()
        equip = hero.split("bool AMoonfallHeroPawn::EquipRightHandFavorite(int32 FavoriteIndex)", 1)[1].split(
            "int32 AMoonfallHeroPawn::HitTestRightHandFavorite()", 1)[0]
        for lock in ("!bInventoryOpen", "bCharacterStatsOpen", "bOptionsOpen",
                     "bAtlasOpen", "bResidentContextOpen", "Health <= 0.f",
                     "FavoriteIndex < 0 || FavoriteIndex > 6"):
            self.assertIn(lock, equip)
        self.assertIn("if (FavoriteIndex == 0)", equip)
        self.assertIn("ReadyRightHandWeapon();", equip)
        self.assertIn("return ReadyRightHandSpell(FavoriteIndex - 1);", equip)
        self.assertIn("EquipRightHandFavorite(int32 FavoriteIndex);", header)
        self.assertNotIn("ToggleRightHandLoadout", hero + header)
        self.assertIn("void AMoonfallHeroPawn::CastLeft()", hero)
        self.assertIn("void AMoonfallHeroPawn::CastRight()", hero)
        config = (GAME / "Config" / "DefaultInput.ini").read_text()
        self.assertIn('ActionName="CastLeft",Key=Z', config)
        self.assertIn('ActionName="CastRight",Key=X', config)
        self.assertNotIn("Key=V)", config)
        self.assertNotIn("ToggleRightHandLoadout", config)

    def test_inventory_favorites_mouse_and_controller_areas_match_hud(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        clicks = hero.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split(
            "\n}", 1)[0]
        self.assertIn("const int32 Favorite = HitTestRightHandFavorite();", clicks)
        self.assertIn("EquipRightHandFavorite(Favorite);", clicks)
        hit = hero.split("int32 AMoonfallHeroPawn::HitTestRightHandFavorite() const", 1)[1].split(
            "// Native UE5 melee", 1)[0]
        for geometry in ("Left + 18.f", "Top + 119.f", "(PanelWidth - 36.f) / 7.f"):
            self.assertIn(geometry, hit)
            self.assertIn(geometry, hud)
        self.assertIn("StripY + 22.f", hit)
        self.assertIn("MouseX - StripX", hit)
        self.assertIn("for (int32 Slot = 0; Slot < 7; ++Slot)", hud)
        self.assertIn("ActiveFavorite == Slot", hud)
        # Inventory slot zero must say sword, not W: W only moves forward.
        self.assertIn('TEXT("SWORD")', hud)
        self.assertNotIn('TEXT("SWD")', hud)
        self.assertNotIn('Slot == 0 ? TEXT("W")', hud)
        for direction, offset in (("Left", "+ 6"), ("Right", "+ 1")):
            block = hero.split(f"void AMoonfallHeroPawn::Options{direction}()", 1)[1].split(
                "\n}", 1)[0]
            self.assertIn("if (bInventoryOpen) {", block)
            self.assertIn("!bCharacterStatsOpen && !bOptionsOpen", block)
            self.assertIn("EquipRightHandFavorite(", block)
            self.assertIn(offset, block)
        self.assertIn("RIGHT HAND: %s  |  B: choose", hud)
        self.assertNotIn("V / D-PAD LEFT", hud)

    def test_equipped_hand_survives_restart_without_persisting_transient_hand_mode(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        save_header = (SRC / "MoonfallPersistentSave.h").read_text()
        begin = hero.split("void AMoonfallHeroPawn::BeginPlay()", 1)[1].split(
            "void AMoonfallHeroPawn::Tick(", 1)[0]
        spell = hero.split("bool AMoonfallHeroPawn::ReadyRightHandSpell(int32 School)", 1)[1].split(
            "void AMoonfallHeroPawn::ReadyRightHandWeapon()", 1)[0]
        weapon = hero.split("void AMoonfallHeroPawn::ReadyRightHandWeapon()", 1)[1].split(
            "bool AMoonfallHeroPawn::EquipRightHandFavorite(", 1)[0]
        self.assertIn('GConfig->GetBool(TEXT("Moonfall.Gameplay"), TEXT("RightHandSpellReadied"), bRightHandSpellReadied, GGameUserSettingsIni)', begin)
        self.assertIn('GConfig->SetBool(TEXT("Moonfall.Gameplay"), TEXT("RightHandSpellReadied"), true, GGameUserSettingsIni)', spell)
        self.assertIn('GConfig->SetBool(TEXT("Moonfall.Gameplay"), TEXT("RightHandSpellReadied"), false, GGameUserSettingsIni)', weapon)
        for method in (spell, weapon):
            self.assertIn('GConfig->Flush(false, GGameUserSettingsIni);', method)
        self.assertIn("RightSpell = FMath::Clamp(Save->RightSpell, 0, 5);", hero)
        # Equipment schema evolution is independent of the right-hand preference.
        # Keep the durable spell selection in the save and the hand mode in settings.
        saver = hero.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split(
            "bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        self.assertIn("UPROPERTY() int32 RightSpell = 1;", save_header)
        self.assertIn("Save->RightSpell = RightSpell;", saver)
        self.assertNotIn("RightHandSpellReadied", save_header)
        self.assertNotIn("RightHandSpellReadied", saver)

    def test_active_hand_hud_disambiguates_heal_and_sword(self):
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        self.assertIn('TEXT("SWORD")', hud)
        self.assertIn('TEXT("SPELL 4: HEAL")', hud)
        self.assertIn('FMath::Clamp(Hero->RightSpell + 1, 1, 6)', hud)
        self.assertIn('RIGHT HAND: %s  |  B: choose', hud)
        self.assertNotIn("V / D-PAD LEFT", hud)

    def test_sword_flow_clears_only_after_safe_respawn(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        respawn = hero.split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[1].split(
            "// One unified roster.", 1)[0]
        self.assertLess(respawn.index("if (!bFoundSafeRespawn) {"),
                        respawn.index("MoonfallOmniattack::Reset(SwordFlow);"))
        for item in ("MoonfallOmniattack::Reset(SwordFlow);",
                     "CurrentSwordAngle = -1;", "SwordFlowStep = 0;",
                     "NextMeleeAttackAt = 0.f;", "HitComboStage = 0;",
                     "LastHitComboTarget.Reset();"):
            self.assertIn(item, respawn)

    def test_successful_respawn_clears_transient_actions(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        respawn = hero.split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[1].split(
            "// One unified roster.", 1)[0]
        recovered = respawn.split("if (!bFoundSafeRespawn) {", 2)[-1]
        for token in ("StopJumping();EndSprint();EndGuard();",
                      "CancelFishingWithFeedback();",
                      "FinisherMomentumUntil = -1.f;",
                      "RecentCompanionAssistTarget.Reset();RecentCompanionAssistHitAt=-100.f;"):
            self.assertIn(token, recovered)
        guard = "if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;"
        for callback in ("CancelFishingWithFeedback();", "ReconcileMasteryOrbOverlaps();",
                         "ReadyRightHandWeapon();", "RestorePendingWorldEquipmentDrops();"):
            self.assertIn(callback + "\n " + guard, recovered)

    def test_character_creator_leaves_movement_arrows_unbound(self):
        creator = (SRC / "MoonfallCharacterCreationWidget.cpp").read_text()
        for key in ("Left", "Right", "Up", "Down"):
            self.assertNotIn("Key == EKeys::" + key, creator)
        self.assertIn("Key == EKeys::PageUp", creator)
        self.assertIn("Key == EKeys::PageDown", creator)
        self.assertIn("EKeys::Gamepad_DPad_Left", creator)
        self.assertIn("EKeys::Gamepad_DPad_Right", creator)

    def test_movement_keys_are_exclusively_movement(self):
        lines = (GAME / "Config" / "DefaultInput.ini").read_text().splitlines()
        reserved = {"W", "A", "S", "D", "Up", "Down", "Left", "Right"}
        for line in lines:
            if not line.startswith("+ActionMappings="):
                continue
            action, _, key = line.partition("Key=")
            self.assertNotIn(key.rstrip(")"), reserved, action)
        for key in reserved:
            self.assertTrue(any(line.startswith("+AxisMappings=")
                                and "Key=" + key + ")" in line for line in lines), key)
        self.assertTrue(any('ActionName="RightHandAction",Key=Gamepad_RightTrigger'
                            in line for line in lines))
        self.assertFalse(any('ToggleRightHandLoadout' in line for line in lines))
        self.assertFalse(any('Key=V)' in line for line in lines))
        self.assertFalse(any("\\n" in line for line in lines))


    def test_committed_swing_preserves_physical_weapon_and_live_encounter(self):
        hero=(SRC / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        melee=hero.split("void AMoonfallHeroPawn::MeleeAttack()",1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()",1)[0]
        self.assertIn("SwingWeaponInstance=WornRuneInstanceIds[0]",melee)
        self.assertIn("WornRuneInstanceIds[0]==SwingWeaponInstance",melee)
        self.assertIn("GetWorld()==SwingWorld.Get()",melee)
        self.assertIn("!GetWorld()->IsPaused()",melee)
        self.assertIn("!Enemy->HasLiveEncounterParent()",melee)
        self.assertIn("!Extra->HasLiveEncounterParent()",melee)
        self.assertNotIn("CleaveDamageScale(ResolvedSwordAngle,SecondaryIndex++)",melee)
        self.assertLess(melee.index("if(!FMath::IsFinite(SideDamage)||SideDamage<=0.f)continue;"),
                        melee.index("++SecondaryIndex;"))

if __name__ == "__main__":
    unittest.main()
