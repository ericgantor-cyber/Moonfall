"""UE5 Spell Book: executable engine-free layout checks and gameplay contracts."""
import pathlib
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SRC = ROOT / "MoonfallUnreal" / "Source" / "MoonfallUnreal"
HERO = SRC / "MoonfallHeroPawn.cpp"
HUD = SRC / "MoonfallCombatHUD.cpp"
HEADER = SRC / "MoonfallHeroPawn.h"


class UnrealSpellBookTests(unittest.TestCase):
    def test_spell_fx_cleanup_cancels_owned_timers(self):
        hero = HERO.read_text()
        header = HEADER.read_text()
        self.assertIn("TArray<FActiveSpellFX,TInlineAllocator<4>>", header)
        spawn = hero.split("bool AMoonfallHeroPawn::TryPlayBoundedSpellFX(", 1)[1].split(
            "void AMoonfallHeroPawn::ClearActiveSpellFX()", 1)[0]
        self.assertIn("ClearTimer(ActiveSpellImpactFX[I].Cleanup)", spawn)
        self.assertIn("SetTimer(Entry.Cleanup", spawn)
        self.assertIn("bClearingSpellFX||bSpawningSpellFX", spawn)
        self.assertIn("SpawnEpoch!=SpellFXEpoch", spawn)
        self.assertIn("++SpellFXEpoch;", hero)
        clear = hero.split("void AMoonfallHeroPawn::ClearActiveSpellFX()", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        self.assertLess(clear.index("ActiveSpellImpactFX.Reset()"), clear.index("ClearTimer(Entry.Cleanup)"))
        self.assertLess(clear.index("ClearTimer(Entry.Cleanup)"), clear.index("Component->DestroyComponent()"))
        for name in ("EndPlay(", "RespawnAtCheckpoint()"):
            body = hero.split("void AMoonfallHeroPawn::" + name, 1)[1]
            self.assertIn("ClearActiveSpellFX();", body[:1000])
        self.assertIn("if (bReduceMotion) { ImpactCameraOffset = 0.f; ClearActiveSpellFX(); }", hero)

    def test_catalog_and_pointer_geometry_compile_and_run(self):
        compiler = shutil.which("g++") or shutil.which("clang++")
        if compiler is None:
            self.skipTest("C++17 compiler unavailable")
        code = r"""
#include "MoonfallSpellBook.h"
#include "MoonfallOmniattack.h"
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <limits>
int main() {
 using namespace MoonfallSpellBook;
 static_assert(SpellCount==6, "six existing spell schools");
 static_assert(Spells[3].bHealing, "school 3 is restoration");
 static_assert(!Spells[0].bHealing && !Spells[5].bHealing, "no free offensive heals");
 const float expectedCost[] = {16.f,13.f,22.f,25.f,18.f,14.f};
 const float expectedCooldown[] = {0.8f,0.65f,1.2f,2.f,1.f,0.9f};
 for (int i=0; i<6; ++i) {
  if (!IsValid(i) || Spells[i].ManaCost != expectedCost[i] ||
      Spells[i].Cooldown != expectedCooldown[i] ||
      !Spells[i].Name || !Spells[i].Name[0] ||
      !Spells[i].Description || !Spells[i].Description[0]) return 1;
 }
 if (IsValid(-1) || IsValid(6)) return 2;
 for (const auto pair : {320,480,760,1280,1920}) {
  const auto bag = Layout(static_cast<float>(pair),720.f,false);
  const auto g = Layout(static_cast<float>(pair),720.f,true);
  if (Hit(bag,bag.TabX+3.f,bag.TabY+3.f,false)!=Tab) return 3;
  if (Hit(bag,bag.RowX+4.f,bag.RowY+4.f,false)!=None) return 4;
  if (g.Width<bag.Width) return 5; // Opening expands the reading surface.
  if (Hit(g,g.TabX+3.f,g.TabY+3.f,true)!=Tab) return 6;
  for (int i=0; i<SpellCount; ++i) {
   const float y=g.RowY+i*g.RowGap+g.RowHeight*0.5f;
   if (Hit(g,g.RowX+3.f,y,true)!=i) return 7;
  }
  if (Hit(g,g.EquipLeftX+3.f,g.EquipY+3.f,true)!=EquipLeft) return 8;
  if (Hit(g,g.EquipRightX+3.f,g.EquipY+3.f,true)!=EquipRight) return 9;
  if (Hit(g,g.Left-100.f,g.Top-100.f,true)!=None) return 10;
  if (g.EquipLeftX+g.EquipWidth>=g.EquipRightX) return 11;
  if (Hit(g,g.CloseX+14.f,g.CloseY+14.f,true)!=Close) return 21;
  if (Hit(bag,bag.CloseX+14.f,bag.CloseY+14.f,false)!=None) return 22;
  if (g.CloseX+g.CloseSize>g.Left+g.Width || g.CloseY+g.CloseSize>=g.TabY) return 23;
 }
 for (int width : {320,480,760,1280,1920}) {
  for (int height : {360,400,480,540,600,720,1080}) {
   const auto g = Layout(static_cast<float>(width),static_cast<float>(height),true);
   if (!HasCompactReadiness(g)) return 31;
   if (height>=480 && !HasFullDetails(g)) return 32;
   if (ReadinessY(g)<g.RowY+5.f*g.RowGap+g.RowHeight) return 33;
   if (ReadinessY(g)+ReadinessLineGap(g)+16.f>g.EquipY) return 34;
   for (int i=0;i<SpellCount;++i) {
    if (Hit(g,g.RowX+4.f,g.RowY+i*g.RowGap+g.RowHeight*0.5f,true)!=i) return 35;
   }
   if (Hit(g,g.EquipLeftX+4.f,g.EquipY+4.f,true)!=EquipLeft) return 36;
   if (Hit(g,g.EquipRightX+4.f,g.EquipY+4.f,true)!=EquipRight) return 37;
  }
 }
 // Shared mouse geometry and controller selection preserve separate action IDs.
 for(int W:{320,480,760,1280,1920}){
  const auto G=Layout(float(W),720.f,true);
  if(SageTabWidth(G)>=70.f&&Hit(G,SageTabX(G)+3.f,G.TabY+3.f,true)!=SagePage)return 41;
  for(int I=0;I<6;++I){
   if(Hit(G,G.RowX+3.f,G.RowY+I*G.RowGap+3.f,true,true)!=SageRowActionBase+I)return 42;
  }
  if(Hit(G,G.EquipLeftX+3.f,G.EquipY+3.f,true,true)!=EquipLeft)return 43;
  if(Hit(G,G.EquipRightX+3.f,G.EquipY+3.f,true,true)!=EquipRight)return 44;
 }
 for(int Id=1;Id<=6;++Id){
  const int School=TechniqueSchool(Id),Partner=TechniquePartner(Id);
  if(School<0||Partner<0||static_cast<int>(ReactionPair(School,Partner))!=Id)return 45;
  const int Rank=(Id==2||Id==4||Id==5)?9:8;
  const int Bosses=Rank==9?15:10;
  const unsigned Bit=1u<<(Id+5);
  if(!TechniqueUnlocked(Id,Rank,Rank,Bosses,Bit)||TechniqueUnlocked(Id,Rank-1,Rank,Bosses,Bit)
    ||TechniqueUnlocked(Id,Rank,Rank,Bosses-1,Bit)||TechniqueUnlocked(Id,Rank,Rank,Bosses,0u))return 46;
  if(ActiveTechnique(Id,School,Id,true,false,0)!=Id||ActiveTechnique(Id,School,Id,true,true,0)!=0
    ||ActiveTechnique(Id,School,Id,true,true,Id)!=Id||ActiveTechnique(Id,School,0,true,false,0)!=0
    ||ActiveTechnique(Id,School,Id,false,false,0)!=0)return 47;
  for(int Saved=-1;Saved<=7;++Saved)for(int S=-1;S<=6;++S){
   const int Expected=Saved==Id&&S==School?Id:0;
   if(Saved==Id&&RestorableSageTechnique(Saved,S,Rank,Rank,Bosses,Bit)!=Expected)return 52;
   if(RestorableSageTechnique(Saved,S,0,0,0,0u)!=0)return 53;
  }
  if(RestorableSageTechnique(Id,School,Rank,Rank,Bosses,Bit)!=Id
     ||RestorableSageTechnique(Id,School,Rank,Rank,Bosses,0u)!=0
     ||RestorableSageTechnique(Id,School,Rank,Rank,Bosses,Bit|4096u)!=0)return 54;
  FDebuffs D{};
  if(ApplySageTechnique(Id,D,0.f,false)||!ApplySageTechnique(Id,D,0.f,true))return 48;
  if(Id==1&&!Frozen(D,0.f,true))return 49;
  if((Id==2||Id==3||Id==5)&&!DebuffActive(D.WeakenUntil,0.f))return 50;
  if((Id==4||Id==5||Id==6)&&!DebuffActive(D.ChillUntil,0.f))return 51;
 }
 // Full research archive must fit at standard desktop resolutions.
 for(int W:{760,1024,1280,1920,2560})for(int H:{624,720,768,900,1080,1440}){
  const auto G=Layout(float(W),float(H),true);
  if(!HasMasteryDetails(G)||!HasSageDetails(G)||!HasSageDiscoveryDetails(G)||!HasSageEncounterDetails(G))return 55;
  if(G.DetailsY+222.f>G.EquipY+0.001f)return 56;
  if(G.RowHeight<25.f||G.DetailsY<G.RowY+5.f*G.RowGap+G.RowHeight)return 57;
  if(Hit(G,(G.EquipLeftX+3.f)*G.Scale,(G.EquipY+3.f)*G.Scale,true)!=EquipLeft)return 58;
 }
 // Measured labels never grow above preferred size or spill over row bounds.
 if(FitLabelScale(1.f,100.f,20.f,200.f,30.f)!=1.f)return 72;
 if(FitLabelScale(1.f,100.f,20.f,50.f,30.f)!=0.5f)return 73;
 if(FitLabelScale(1.f,100.f,20.f,200.f,10.f)!=0.5f)return 74;
 if(FitLabelScale(1.f,0.f,20.f,200.f,30.f)!=0.f)return 75;
 if(FitLabelScale(1.f,100.f,20.f,-1.f,30.f)!=0.f)return 76;
 if(FitLabelScale(std::numeric_limits<float>::quiet_NaN(),100.f,20.f,200.f,30.f)!=0.f)return 77;
 // Shared logical viewport maps physical pointer coordinates in either direction.
 for(int W:{1280,1920,2560,3440,3840,4096})for(int H:{720,1080,1440,2160}){
  const auto V=MoonfallMenuScale::Viewport(float(W),float(H));
  if(V.Scale<1.f||V.Scale>2.f||std::fabs(V.Width*V.Scale-W)>0.01f||std::fabs(V.Height*V.Scale-H)>0.01f)return 67;
  for(float X:{0.f,10.f,V.Width*0.5f,V.Width})
   if(std::fabs(V.ToLogical(V.ToPhysical(X))-X)>0.001f)return 68;
  for(float Y:{0.f,12.f,V.Height*0.5f,V.Height})
   if(std::fabs(V.ToLogical(V.ToPhysical(Y))-Y)>0.001f)return 69;
 }
 if(MoonfallMenuScale::Resolve(0.f,2160.f)!=1.f||MoonfallMenuScale::Resolve(std::numeric_limits<float>::quiet_NaN(),2160.f)!=1.f)return 70;
 // 4K UHD, 1440p, ultrawide and DCI 4K: physical input must map to the
 // same logical row/action as rendering, including the closed bag tab.
 if(GrimoireScale(3840.f,2160.f,true)!=2.f||GrimoireScale(1920.f,1080.f,true)!=1.f)return 59;
 if(std::fabs(GrimoireScale(2560.f,1440.f,true)-4.f/3.f)>0.001f)return 60;
 if(GrimoireScale(3840.f,1080.f,true)!=1.f||GrimoireScale(3840.f,2160.f,false)!=2.f)return 61;
 for(int W:{2560,3440,3840,4096,5120})for(int H:{1080,1440,2160}){
  const auto G=Layout(float(W),float(H),true);
  const float S=G.Scale;
  if(S<1.f||S>2.f||G.Left*S<0.f||G.Top*S<0.f
     ||(G.Left+G.Width)*S>float(W)+0.01f||(G.Top+G.Height)*S>float(H)+0.01f)return 62;
  if(!HasSageEncounterDetails(G))return 63;
  for(int I=0;I<6;++I){
   const float X=(G.RowX+3.f)*S,Y=(G.RowY+I*G.RowGap+G.RowHeight*0.5f)*S;
   if(Hit(G,X,Y,true)!=I||Hit(G,X,Y,true,true)!=SageRowActionBase+I)return 64;
  }
  if(Hit(G,(G.EquipLeftX+3.f)*S,(G.EquipY+3.f)*S,true,true)!=EquipLeft
    ||Hit(G,(G.EquipRightX+3.f)*S,(G.EquipY+3.f)*S,true,true)!=EquipRight
    ||Hit(G,(G.CloseX+3.f)*S,(G.CloseY+3.f)*S,true)!=Close
    ||Hit(G,(SageTabX(G)+3.f)*S,(G.TabY+3.f)*S,true)!=SagePage)return 65;
  const auto Bag=Layout(float(W),float(H),false);
  if(Bag.Scale!=S||Hit(Bag,(Bag.TabX+3.f)*S,(Bag.TabY+3.f)*S,false)!=Tab)return 66;
  const auto BV=MoonfallMenuScale::Viewport(float(W),float(H));
  if(std::fabs(Bag.Left-(BV.Width-Bag.Width-12.f))>0.001f||std::fabs(Bag.Top-(BV.Height-Bag.Height)*0.5f)>0.001f)return 71;
 }
 // All ten distinct hostile pairs react in either order. Existing Sage IDs
 // remain stable, and restoration never forms a hostile pair.
 {
  const int Schools[]={0,1,2,4,5};
  unsigned Seen=0;
  for(int A:Schools)for(int B:Schools){
   const auto Id=ReactionPair(A,B);
   if(A==B){if(Id!=ReactionId::None)return 106;continue;}
   if(Id==ReactionId::None||Id!=ReactionPair(B,A)||!ReactionName(Id)[0])return 107;
   Seen|=1u<<static_cast<unsigned>(Id);
   FElementMark Mark{A,13.f};
   if(ReactionMultiplier(Mark,B,10.f,false)!=1.10f||
      ReactionMultiplier(Mark,B,10.f,true)!=1.05f||
      ReactionMultiplier(Mark,B,13.f,false)!=1.f)return 108;
   CommitElementMark(Mark,B,10.f,false);
   if(MarkActive(Mark,10.f))return 109;
  }
  if(Seen!=2046u||ReactionPair(3,0)!=ReactionId::None||
     ReactionPair(-1,0)!=ReactionId::None||ReactionPair(6,5)!=ReactionId::None)return 110;
  static_assert(static_cast<int>(ReactionId::WildGrowth)==6);
  const ReactionId NewIds[]={ReactionId::ArcaneFlare,ReactionId::CrystalRupture,
       ReactionId::WinterThorns,ReactionId::TempestBloom};
  for(auto Id:NewIds){
   FDebuffs D{};FPeriodicState P{};
   const auto E=ApplyReactionEffect(Id,D,P,40.f,10.f,true);
   if(E.RecoverySeconds<0.f||E.RecoverySeconds>0.65f||Frozen(D,10.f,true))return 111;
   if(Id==ReactionId::ArcaneFlare&&(!PeriodicActive(P.Burn,10.f)||E.RecoverySeconds!=0.35f))return 112;
   if(Id==ReactionId::CrystalRupture&&(!DebuffActive(D.ChillUntil,10.f)||E.RecoverySeconds!=0.45f))return 113;
   if(Id==ReactionId::WinterThorns&&(!PeriodicActive(P.Frost,10.f)||!DebuffActive(D.ChillUntil,10.f)||!DebuffActive(D.WeakenUntil,10.f)))return 114;
   if(Id==ReactionId::TempestBloom&&(!PeriodicActive(P.Poison,10.f)||!DebuffActive(D.WeakenUntil,10.f)||E.RecoverySeconds!=0.25f))return 115;
   FDebuffs Rejected{};FPeriodicState Empty{};
   const auto R=ApplyReactionEffect(Id,Rejected,Empty,40.f,10.f,false);
   if(R.PeriodicChanged||R.RecoverySeconds!=0.f||StatusSnapshot(Rejected,Empty,10.f,true,false,0.f).Count!=0)return 116;
  }
 }
 // Integration: the three new periodic-producing reactions can deliver
 // exactly one clamped lethal tick and the correct elemental presentation.
 {
  const ReactionId Cases[]={ReactionId::ArcaneFlare,ReactionId::WinterThorns,ReactionId::TempestBloom};
  const int Schools[]={0,1,5};
  const int Styles[]={5,2,3};
  for(int I=0;I<3;++I){
   FDebuffs D{};FPeriodicState P{};
   if(!ApplyReactionEffect(Cases[I],D,P,100.f,10.f,true).PeriodicChanged)return 117;
   float Burn=ConsumePeriodic(P.Burn,10.5f),Frost=ConsumePeriodic(P.Frost,10.5f),Poison=ConsumePeriodic(P.Poison,10.5f);
   if(PeriodicVictorySchool(Burn,Frost,Poison)!=-1||PeriodicDamage(1.f,Burn+Frost+Poison)!=0.f)return 118;
   Burn=ConsumePeriodic(P.Burn,11.f);Frost=ConsumePeriodic(P.Frost,11.f);Poison=ConsumePeriodic(P.Poison,11.f);
   const int School=PeriodicVictorySchool(Burn,Frost,Poison);
   if(School!=Schools[I]||PeriodicDamage(1.f,Burn+Frost+Poison)!=1.f||
      MoonfallOmniattack::SpellExecutionStyle(School,false)!=Styles[I])return 119;
   if(ConsumePeriodic(P.Burn,11.f)+ConsumePeriodic(P.Frost,11.f)+ConsumePeriodic(P.Poison,11.f)!=0.f)return 120;
  }
  if(PeriodicVictorySchool(2.f,2.f,2.f)!=0||PeriodicVictorySchool(0.f,2.f,2.f)!=1||
     PeriodicVictorySchool(0.f,0.f,2.f)!=5||PeriodicVictorySchool(-1.f,2.f,3.f)!=-1||
     PeriodicDamage(0.f,5.f)!=0.f||MoonfallOmniattack::SpellExecutionStyle(3,false)!=0)return 121;
 }
 // Malformed reinforcement must not amplify an existing elemental effect.
 {
  FPeriodicState P{};
  if(!ApplyPeriodic(P,5,20.f,10.f,true))return 101;
  const auto Before=P.Poison;
  for(int School:{-1,2,3,4,6})
   if(ReinforcePeriodic(P,School,20.f,10.5f))return 102;
  for(float Damage:{-1.f,0.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()})
   if(ReinforcePeriodic(P,5,Damage,10.5f))return 103;
  if(P.Poison.Damage!=Before.Damage||P.Poison.Next!=Before.Next
     ||P.Poison.Until!=Before.Until||P.Poison.Remaining!=Before.Remaining)return 104;
  if(!ReinforcePeriodic(P,5,20.f,10.5f)||P.Poison.Damage<=Before.Damage
     ||P.Poison.Next!=Before.Next||P.Poison.Until!=Before.Until
     ||P.Poison.Remaining!=Before.Remaining)return 105;
 }
 const auto ready = Evaluate(0,100.f,100.f,70.f,100.f,1.f,5.f,-100.f,0.f);
 if (ready.State!=EReadiness::Ready || ready.CooldownRemaining!=0.f) return 12;
 const auto cooldown = Evaluate(0,100.f,100.f,70.f,100.f,1.f,0.2f,0.f,0.f);
 if (cooldown.State!=EReadiness::Cooldown ||
     std::fabs(cooldown.CooldownRemaining-0.6f)>0.001f) return 13;
 const auto withHaste = Evaluate(0,100.f,100.f,70.f,100.f,1.f,0.7f,0.f,0.20f);
 if (withHaste.State!=EReadiness::Ready) return 14;
 const auto noMana = Evaluate(0,5.f,100.f,70.f,100.f,1.f,5.f,-100.f,0.f);
 if (noMana.State!=EReadiness::LowMana || noMana.ManaShortfall!=11.f) return 15;
 const auto full = Evaluate(3,100.f,100.f,100.f,100.f,1.f,5.f,-100.f,0.f);
 if (full.State!=EReadiness::FullHealth) return 16;
 const auto canHeal = Evaluate(3,100.f,100.f,50.f,100.f,1.f,5.f,-100.f,0.f);
 if (canHeal.State!=EReadiness::Ready) return 17;
 const auto invalidSchool = Evaluate(6,100.f,100.f,70.f,100.f,1.f,5.f,-100.f,0.f);
 if (invalidSchool.State!=EReadiness::Invalid) return 18;
 const auto invalidMana = Evaluate(1,std::numeric_limits<float>::quiet_NaN(),
   100.f,70.f,100.f,1.f,5.f,-100.f,0.f);
 if (invalidMana.State!=EReadiness::Invalid) return 19;
 const auto invalidHaste = Evaluate(1,100.f,100.f,70.f,100.f,1.f,5.f,-100.f,-1.f);
 if (invalidHaste.State!=EReadiness::Invalid) return 20;
 const auto future = Evaluate(0,100.f,100.f,70.f,100.f,1.f,5.f,6.f,0.f);
 if (future.State!=EReadiness::Invalid) return 24;
 float wait=0.f;
 if (!TryCooldownRemaining(0.8f,0.7f,0.f,0.20f,wait) || wait!=0.f) return 25;
 if (!TryCooldownRemaining(0.8f,0.5f,0.f,0.20f,wait) || wait<=0.f) return 26;
 if (!TryCooldownRemaining(0.8f,0.5f,0.f,0.50f,wait) || std::fabs(wait-(0.8f/1.5f-0.5f))>0.001f) return 27;
 if (TryCooldownRemaining(0.8f,0.7f,0.f,1.01f,wait)) return 31;
 if (TryCooldownRemaining(0.8f,0.7f,0.f,-0.01f,wait)) return 28;
 if (TryCooldownRemaining(0.8f,0.7f,0.f,std::numeric_limits<float>::quiet_NaN(),wait)) return 29;
 if (TryCooldownRemaining(0.8f,-1.f,-2.f,0.f,wait)) return 30;
 return 0;
}
"""
        with tempfile.TemporaryDirectory() as temp:
            cpp = pathlib.Path(temp) / "spellbook.cpp"
            exe = pathlib.Path(temp) / "spellbook"
            cpp.write_text(code)
            subprocess.run([compiler, "-std=c++17", "-Wall", "-Wextra",
                            "-Werror", "-I", str(SRC), str(cpp), "-o", str(exe)],
                           check=True, capture_output=True, text=True)
            subprocess.run([str(exe)], check=True, capture_output=True, text=True)

    def test_sage_variant_persistence_revalidates_after_mastery_load(self):
        hero=HERO.read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        self.assertIn("LeftSageTechnique=0;",save)
        self.assertIn("RightSageTechnique=0;",save)
        self.assertIn("Save->LeftSageTechnique=SavedTechnique(SageTechniques[0],LeftSpell);",hero)
        self.assertIn("Save->RightSageTechnique=SavedTechnique(SageTechniques[1],RightSpell);",hero)
        load=hero.split("bool AMoonfallHeroPawn::LoadWorldProgress()",1)[1].split("void AMoonfallHeroPawn::RespawnAtCheckpoint()",1)[0]
        self.assertIn("IsMasteryCheckpointPreview()&&(Save->LeftSageTechnique!=0||Save->RightSageTechnique!=0)",load)
        self.assertLess(load.index("CampaignElementMastery=LoadedCampaignMastery"),load.index("RestorableSageTechnique("))
        self.assertIn("MoonfallSkillMastery::ElementRank(CampaignElementMastery,Partner)",load)
        self.assertIn("SageTechniques[0]=RestoreTechnique(Save->LeftSageTechnique,LeftSpell);",load)
        self.assertIn("SageTechniques[1]=RestoreTechnique(Save->RightSageTechnique,RightSpell);",load)

    def test_earned_sage_techniques_use_existing_player_cast_transaction(self):
        hero=HERO.read_text()
        hud=HUD.read_text()
        self.assertIn("if(!HasSageTechnique(Id))return false;",hero)
        self.assertIn("SageTechniques[0]=Id;return true;",hero)
        self.assertIn("SageTechniques[1]=Id;return true;",hero)
        self.assertIn("ActiveTechnique(PreparedTechnique,School,",hero)
        self.assertIn("ApplySageTechnique(Technique,Enemy->ElementDebuffs,Time,true)",hero)
        self.assertIn("SageRowActionBase",hero)
        self.assertIn("bCanEquip=VisibleSelection==Hero->SpellBookSelection",hud)
        self.assertIn("SB::LearnedSage(SB::SageTechniqueId(VisibleSelection),LearnedMask)",hud)
        self.assertIn("SB::LearnedSageAt(RowIndex,LearnedMask)",hud)
        self.assertIn("if(LearnedMask&&SB::SageTabWidth(Book)>=70.f)",hud)
        self.assertIn("LearnedSageAt(Hit-MoonfallSpellBook::SageRowActionBase",hero)
        self.assertNotIn('TEXT("[LOCKED]")',hud.split("if(bSagePage){",1)[1].split("}else{",1)[0])

    def test_options_and_wait_use_shared_resolution_transform(self):
        hero=HERO.read_text()
        hud=HUD.read_text()
        self.assertIn("MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY)",hud)
        self.assertIn("MoonfallMenuScale::Viewport(float(Width),float(Height))",hero)
        self.assertIn("MouseX=OptionsViewport.ToLogical(MouseX);",hero)
        self.assertIn("MouseY=OptionsViewport.ToLogical(MouseY);",hero)
        self.assertIn("OptionsCursorX=OptionsViewport.ToLogical(OptionsCursorX);",hud)
        self.assertIn("OptionsCursorY=OptionsViewport.ToLogical(OptionsCursorY);",hud)
        for token in ("MenuWidth - 42.f","MenuWidth - 145.f","MenuWidth - 37.f","MenuTop + 63.f"):
            self.assertIn(token,hero)
            self.assertIn(token,hud)

    def test_character_panel_scales_preview_tabs_and_profession_scroll(self):
        hud=HUD.read_text()
        hero=HERO.read_text()
        self.assertIn("MoonfallCharacterPresentation::Resolve(ProfileViewport.Width,ProfileViewport.Height,",hud)
        self.assertIn("C::HitView(L,V.ToLogical(X),V.ToLogical(Y))",hud)
        self.assertIn("ImageX*BagScale,ImageY*BagScale,ImageW*BagScale,ImageH*BagScale",hud)
        self.assertIn("MouseX=CharacterViewport.ToLogical(MouseX);MouseY=CharacterViewport.ToLogical(MouseY);",hero)
        scroll=hero.split("void AMoonfallHeroPawn::StepProfessionScroll(",1)[1].split("\n}",1)[0]
        self.assertIn("CharacterViewport.Height-24.f",scroll)
        close=hero.split("bool AMoonfallHeroPawn::HitTestInventoryCloseButton(",1)[1].split("\n}",1)[0]
        self.assertIn("MoonfallMenuScale::Viewport(float(Width),float(Height))",close)

    def test_combat_hud_scales_fixed_geometry_not_projected_damage(self):
        hud=HUD.read_text()
        fixed=hud.split("const auto HudViewport=",1)[1].split("// Backpack button shares exact geometry",1)[0]
        self.assertIn("const float HudScale=HudViewport.Scale;",fixed)
        self.assertIn("Size*HudScale",fixed)
        self.assertIn("Thickness*HudScale",fixed)
        self.assertIn("HudViewport.Height-2.28f*OrbRadius",fixed)
        self.assertIn("FMath::Min(HudViewport.Width, HudViewport.Height)",fixed)
        self.assertIn("DrawArc = [this, CX, CY, HudScale]",fixed)
        projected=hud.split("// Reuse one controller lookup for every projected damage label",1)[1]
        self.assertIn("ProjectWorldLocationToScreen",projected)
        self.assertNotIn("HudViewport",projected)
        self.assertNotIn("HudScale",projected)

    def test_inventory_pointer_paths_use_logical_viewport(self):
        hero=HERO.read_text()
        hud=HUD.read_text()
        for name in ("ScrollInventoryToMouseTrack","HitTestInventoryCloseButton",
                     "HitTestInventorySortButton","HitTestInventorySearchButton",
                     "HitTestInventoryEquipButton","HitTestInventoryRingStrip",
                     "HitTestInventoryRow","HitTestInventoryBagDropSurface",
                     "HitTestRightHandFavorite"):
            body=hero.split("AMoonfallHeroPawn::"+name+"(",1)[1].split("\n}",1)[0]
            self.assertIn("MoonfallMenuScale::Viewport(",body,name)
            self.assertEqual(body.count("BagViewport.ToLogical("),2,name)
        self.assertIn("Hero->bCharacterStatsOpen||!Hero->bSpellBookOpen",hud)
        self.assertIn("MX=BagViewport.ToLogical(MX);MY=BagViewport.ToLogical(MY);",hud)
        self.assertIn("true,BagScale);",hud)

    def test_grimoire_scales_render_and_pointer_consistently(self):
        hud=HUD.read_text()
        book=(SRC/"MoonfallSpellBook.h").read_text()
        self.assertIn("const float BookScale=Book.Scale;",hud)
        self.assertIn("DrawText(Label,Ink,X*BookScale,Y*BookScale,Font,Scale*BookScale);",hud)
        self.assertIn("DrawHoverFrame(X*BookScale,Y*BookScale,W*BookScale,H*BookScale);",hud)
        self.assertIn("x/=g.Scale;y/=g.Scale;",book)

    def test_catalog_agrees_with_live_spell_costs_and_cooldowns(self):
        book = (SRC / "MoonfallSpellBook.h").read_text()
        hero = HERO.read_text()
        cast = hero.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split(
            "void AMoonfallHeroPawn::CastLeft()", 1)[0]
        costs = re.search(r"static const float Costs\[6\] = \{([^}]+)\};", cast)
        cooldowns = re.search(r"static const float Cooldowns\[6\] = \{([^}]+)\};", cast)
        self.assertIsNotNone(costs)
        self.assertIsNotNone(cooldowns)
        for numeric_list, expected in (
            (costs, [16,13,22,25,18,14]),
            (cooldowns, [0.8,0.65,1.2,2,1,0.9]),
        ):
            actual = [float(part.strip().removesuffix("f"))
                      for part in numeric_list.group(1).split(",")]
            self.assertEqual(actual, expected)
        self.assertIn('{"Mending Light", "Restoration",', book)
        self.assertIn("static_assert(sizeof(Spells)", book)
        for hand in ("Hand", "1"):
            self.assertIn(f"TryCooldownRemaining(Cooldowns[School], Time, LastCastTime[{hand}], Haste, Remaining)", cast)
        dual = hero.split("void AMoonfallHeroPawn::CastBoth()", 1)[1].split("\n}", 1)[0]
        self.assertNotIn("Cooldowns[", dual)
        self.assertIn("TryCast(LeftSpell, 0, 2.f);", dual)

    def test_cast_state_policy_is_read_only_and_uses_real_per_hand_timers(self):
        book = (SRC / "MoonfallSpellBook.h").read_text()
        hero = HERO.read_text()
        header = HEADER.read_text()
        method = hero.split("MoonfallSpellBook::FCastState AMoonfallHeroPawn::GetSpellBookCastState(",1)[1].split(
            "bool AMoonfallHeroPawn::HandleSpellBookPointer()",1)[0]
        self.assertIn("GetSpellBookCastState(int32 School, bool bLeftHand) const;",header)
        self.assertIn("LastCastTime[bLeftHand ? 0 : 1]",method)
        self.assertIn("GetHasteBonus()",method)
        self.assertIn("SpellPowerMultiplier",method)
        self.assertIn("GetWorld()->GetTimeSeconds()",method)
        self.assertIn("EReadiness::Cooldown",book)
        self.assertIn("EReadiness::FullHealth",book)
        self.assertIn("EReadiness::LowMana",book)
        self.assertIn("EReadiness::Ready",book)
        self.assertNotIn("LineTrace",method)
        self.assertNotIn("TryCast(",method)
        self.assertNotIn("Mana -=",method)

    def test_inventory_only_book_and_safe_two_hand_equip(self):
        hero = HERO.read_text()
        header = HEADER.read_text()
        toggle = hero.split("void AMoonfallHeroPawn::ToggleSpellBook()", 1)[1].split(
            "bool AMoonfallHeroPawn::EquipSpellBookSelection", 1)[0]
        equip = hero.split("bool AMoonfallHeroPawn::EquipSpellBookSelection(bool bLeftHand)", 1)[1].split(
            "bool AMoonfallHeroPawn::HandleSpellBookPointer", 1)[0]
        for guard in ("!bInventoryOpen", "bOptionsOpen", "bAtlasOpen",
                      "bResidentContextOpen", "Health <= 0.f"):
            self.assertIn(guard, toggle)
            self.assertIn(guard, equip)
        self.assertIn("bSpellBookOpen = !bSpellBookOpen;", toggle)
        self.assertIn("bCharacterStatsOpen = false;", toggle)
        self.assertIn("LeftSpell = SpellBookSelection;", equip)
        self.assertIn("return ReadyRightHandSpell(SpellBookSelection);", equip)
        self.assertIn("MoonfallSpellBook::IsValid(SpellBookSelection)", equip)
        self.assertIn("bool bSpellBookOpen = false;", header)
        self.assertIn("int32 SpellBookSelection = 0;", header)
        self.assertIn("if (bInventoryOpen) ToggleSpellBook(); else ActivateRacePower();", header)
        self.assertIn("bSpellBookOpen = false;", hero)
        self.assertIn('ActionName="SpellBook",Key=P', (
            ROOT / "MoonfallUnreal" / "Config" / "DefaultInput.ini").read_text())

    def test_p_opens_spellbook_directly_and_closes_it_without_rebinding_movement(self):
        config = (ROOT / "MoonfallUnreal" / "Config" / "DefaultInput.ini").read_text()
        hero = HERO.read_text()
        header = HEADER.read_text()
        hud = HUD.read_text()
        self.assertEqual(config.count('ActionName="SpellBook",Key=P'), 1)
        self.assertNotIn('ActionName="CharacterStats",Key=P', config)
        self.assertIn('ActionName="CharacterStats",Key=C', config)
        self.assertIn('BindAction(TEXT("SpellBook"), IE_Pressed, this, &AMoonfallHeroPawn::ToggleSpellBookShortcut)', hero)
        self.assertIn("void ToggleSpellBookShortcut();", header)
        self.assertIn("void AMoonfallHeroPawn::ToggleSpellBookShortcut()", hero)
        shortcut = hero.split("void AMoonfallHeroPawn::ToggleSpellBookShortcut()", 1)[1].split(
            "void AMoonfallHeroPawn::ToggleSpellBook()", 1)[0]
        for guard in ("bOptionsOpen", "bAtlasOpen", "bResidentContextOpen",
                      "FocusedResident.IsValid()", "Health <= 0.f",
                      "!FMath::IsFinite(Health)"):
            self.assertIn(guard, shortcut)
        # P must never dismiss the atlas via ToggleInventory's atlas-close path.
        self.assertLess(shortcut.index("bAtlasOpen"),
                        shortcut.index("ToggleInventory();"))
        self.assertIn("if (!bInventoryOpen) {", shortcut)
        self.assertIn("ToggleInventory();", shortcut)
        self.assertIn("if (bInventoryOpen) ToggleSpellBook();", shortcut)
        self.assertIn("if (bSpellBookOpen) {", shortcut)
        self.assertIn("ToggleInventory(); // Also clears the spell-book state", shortcut)
        self.assertIn("ToggleSpellBook();", shortcut)
        self.assertIn("P: spell book / Y", hud)
        self.assertIn("P: CLOSE", hud)
        self.assertNotIn("C / P / A:", hud)
        for movement in ("W", "A", "S", "D", "Up", "Down", "Left", "Right"):
            self.assertTrue(any(line.startswith("+AxisMappings=") and "Key=" + movement + ")" in line
                                for line in config.splitlines()), movement)
            self.assertFalse(any(line.startswith("+ActionMappings=") and "Key=" + movement + ")" in line
                                 for line in config.splitlines()), movement)

    def test_pointer_priority_and_modal_input_safety(self):
        hero = HERO.read_text()
        pointer = hero.split("bool AMoonfallHeroPawn::HandleSpellBookPointer()", 1)[1].split(
            "// Equip from the existing inventory favorites strip", 1)[0]
        self.assertIn("MoonfallSpellBook::Layout(", pointer)
        self.assertIn("MoonfallSpellBook::Hit(", pointer)
        self.assertIn("if (Hit == MoonfallSpellBook::Tab) ToggleSpellBook();", pointer)
        self.assertIn("else if (Hit == MoonfallSpellBook::Close) ToggleSpellBook();", pointer)
        self.assertIn("SpellBookSelection = Hit;", pointer)
        self.assertIn("EquipSpellBookSelection(true)", pointer)
        self.assertIn("EquipSpellBookSelection(false)", pointer)
        left_mouse = hero.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split(
            "\n}", 1)[0]
        right_mouse = hero.split("void AMoonfallHeroPawn::CastRightMouse()", 1)[1].split(
            "\n}", 1)[0]
        self.assertLess(left_mouse.index("HandleSpellBookPointer() || bSpellBookOpen"),
                        left_mouse.index("HitTestInventoryCloseButton()"))
        self.assertLess(left_mouse.index("HandleSpellBookPointer() || bSpellBookOpen"),
                        left_mouse.index("HitTestInventorySortButton()"))
        self.assertLess(right_mouse.index("HandleSpellBookPointer() || bSpellBookOpen"),
                        right_mouse.index("HitTestInventorySortButton()"))
        for direction, expected in (("Up", "StepLearnedEntry(SpellBookSelection,-1,GetLearnedSageMask())"),
                                    ("Down", "StepLearnedEntry(SpellBookSelection,1,GetLearnedSageMask())")):
            fn = hero.split(f"void AMoonfallHeroPawn::Options{direction}()", 1)[1].split("\n}",1)[0]
            self.assertIn("if (bSpellBookOpen)", fn)
            self.assertIn(expected, fn)
        for direction, expected in (("Left", "EquipSpellBookSelection(true)"),
                                    ("Right", "EquipSpellBookSelection(false)")):
            fn = hero.split(f"void AMoonfallHeroPawn::Options{direction}()", 1)[1].split("\n}",1)[0]
            self.assertIn("if (bInventoryOpen && bSpellBookOpen)", fn)
            self.assertIn(expected, fn)
        self.assertIn("if (bSpellBookOpen) { bSpellBookOpen = false; return; }", hero)
        self.assertIn("if (HandleSpellBookPointer() || bSpellBookOpen) return;", left_mouse)
        self.assertIn("if (HandleSpellBookPointer() || bSpellBookOpen) return;", right_mouse)

    def test_book_is_drawn_using_shared_geometry_with_actual_spell_details(self):
        book = (SRC / "MoonfallSpellBook.h").read_text()
        hud = HUD.read_text()
        self.assertIn("MoonfallSpellBook::Layout(Canvas->SizeX, Canvas->SizeY, Hero->bSpellBookOpen)", hud)
        self.assertIn("0.f,0.f,Canvas->SizeX,Canvas->SizeY", hud)
        self.assertIn("THE GRIMOIRE", hud)
        self.assertIn("GetSpellBookCastState(SelectedSpell,true)", hud)
        self.assertIn("GetSpellBookCastState(SelectedSpell,false)", hud)
        self.assertIn('TEXT("READY TO HEAL")', hud)
        self.assertIn('TEXT("READY TO AIM")', hud)
        self.assertIn('TEXT("FULL HEALTH")', hud)
        self.assertIn('TEXT("COOLDOWN %.1fs")', hud)
        self.assertIn('TEXT("NEED %.0f MANA")', hud)
        self.assertIn("FMath::CeilToFloat(State.ManaShortfall)", hud)
        self.assertIn("FMath::Max(0.1f,State.CooldownRemaining)", hud)
        self.assertIn("MoonfallSpellBook::HasFullDetails(Book)", hud)
        self.assertIn("MoonfallSpellBook::HasCompactReadiness(Book)", hud)
        self.assertIn("MoonfallSpellBook::ReadinessY(Book)", hud)
        self.assertIn("MoonfallSpellBook::ReadinessLineGap(Book)", hud)
        self.assertIn("MoonfallSpellBook::Spells[School]", hud)
        self.assertIn("MoonfallSpellBook::Spells[SelectedSpell]", hud)
        self.assertIn("Book.RowY + School*Book.RowGap", hud)
        self.assertIn("Book.EquipLeftX,Book.EquipY", hud)
        self.assertIn("Book.EquipRightX,Book.EquipY", hud)
        self.assertIn("Book.TabX, Book.TabY", hud)
        self.assertIn("Book.CloseX,Book.CloseY,Book.CloseSize,Book.CloseSize", hud)
        self.assertIn('TEXT("SPELL BOOK")', hud)
        self.assertIn('TEXT("EQUIP LEFT")', hud)
        self.assertIn('TEXT("EQUIP RIGHT")', hud)
        self.assertIn("Entry.ManaCost", hud)
        self.assertIn("Entry.Cooldown", hud)
        self.assertIn("bLeft ? TEXT(\"[L]\")", hud)
        self.assertIn("bRight ? TEXT(\"[R]\")", hud)
        self.assertIn("inline int Hit(", book)


    def test_inventory_mutations_reject_nonfinite_health(self):
        # A corrupted Blueprint health value (NaN or infinity) must not
        # bypass the alive-player guard and mutate inventory or salvage.
        hero = HERO.read_text()
        signatures = (
            ("bool", "SalvageInventoryItem"),
            ("bool", "UpgradeInventoryItem"),
            ("bool", "ReforgeInventoryItemAffix"),
            ("bool", "AscendInventoryItemRarity"),
            ("int32", "ForgeInventoryItemLevels"),
            ("bool", "EquipInventoryItemWithPreviousTier"),
        )
        for return_type, method in signatures:
            with self.subTest(method=method):
                start = f"{return_type} AMoonfallHeroPawn::{method}("
                body = hero.split(start, 1)[1].split("\n}", 1)[0]
                before_item_access = body.split("InventoryItemCodes[InventoryIndex]", 1)[0]
                self.assertIn("Health < 0.f" if method == "EquipInventoryItemWithPreviousTier" else "Health <= 0.f", before_item_access)
                self.assertIn("!FMath::IsFinite(Health)", before_item_access)

    def test_direct_equip_and_batch_forge_refuse_non_bag_pages(self):
        hero = HERO.read_text()
        for signature, end in (
            ("bool AMoonfallHeroPawn::EquipInventoryItem(", "namespace {"),
            ("int32 AMoonfallHeroPawn::ForgeInventoryItemLevels(",
             "void AMoonfallHeroPawn::ForgeFiveSelectedInventoryItem()"),
        ):
            with self.subTest(signature=signature):
                body = hero.split(signature, 1)[1].split(end, 1)[0]
                self.assertIn("!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen", body)
                self.assertIn("|| bOptionsOpen", body)
                self.assertLess(body.index("bSpellBookOpen"),
                                body.index("InventoryItemCodes.IsValidIndex"))

    def test_direct_salvage_enforces_modal_ownership(self):
        hero = HERO.read_text()
        salvage = hero.split("bool AMoonfallHeroPawn::SalvageInventoryItem(", 1)[1].split(
            "bool AMoonfallHeroPawn::UpgradeInventoryItem(", 1)[0]
        self.assertIn("!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen", salvage)
        self.assertIn("|| bAtlasOpen || bResidentContextOpen || Health <= 0.f", salvage)
        self.assertLess(salvage.index("bSpellBookOpen"), salvage.index("InventoryItemCodes.RemoveAt"))
        self.assertLess(salvage.index("bSpellBookOpen"), salvage.index("Salvage ="))

    def test_currency_layout_portable_bounds(self):
        compiler = shutil.which("g++") or shutil.which("clang++")
        if compiler is None:
            self.skipTest("C++17 compiler unavailable")
        code = r"""
#include "MoonfallCurrencyLayout.h"
#include "MoonfallMoney.h"
#include <cassert>
#include <limits>
int main() {
 using namespace MoonfallCurrencyLayout;
 using MoonfallMoney::BagSpace;
 for(int cap=100;cap<=500;cap+=50){
  assert(MoonfallMoney::BagSpaceStatus(0,cap)==BagSpace::Normal);
  assert(MoonfallMoney::BagSpaceStatus(cap-cap/10-1,cap)==BagSpace::Normal);
  assert(MoonfallMoney::BagSpaceStatus(cap-cap/10,cap)==BagSpace::NearFull);
  assert(MoonfallMoney::BagSpaceStatus(cap-1,cap)==BagSpace::NearFull);
  assert(MoonfallMoney::BagSpaceStatus(cap,cap)==BagSpace::Full);
  assert(MoonfallMoney::BagSpaceStatus(cap+1,cap)==BagSpace::OverCapacity);
  assert(!MoonfallMoney::BagHasRoom(cap,cap));
 }
 assert(MoonfallMoney::BagSpaceStatus(-1,100)==BagSpace::Invalid);
 assert(MoonfallMoney::BagSpaceStatus(0,101)==BagSpace::Invalid);
 for(int w=320;w<=1600;w+=40)for(int h=304;h<=1000;h+=40){
  auto button=ResolveBagButton(float(w),float(h));
  assert(button.Valid && button.W>=64 && button.X>=0 && button.X+button.W<=w);
  assert(button.Y>=0 && button.Y+button.H<=h);
  assert(button.Hit(button.X,button.Y));
  assert(!button.Hit(button.X+button.W,button.Y));
  assert(!button.Hit(button.X,button.Y+button.H));
  assert(!button.Hit(std::numeric_limits<float>::quiet_NaN(),button.Y));
 }
 const auto Bag1080=ResolveBagButton(1920.f,1080.f);
 const auto Bag4K=ResolveBagButton(3840.f,2160.f);
 assert(Bag1080.Valid&&Bag4K.Valid);
 assert(Bag4K.X==2.f*Bag1080.X&&Bag4K.Y==2.f*Bag1080.Y);
 assert(Bag4K.W==2.f*Bag1080.W&&Bag4K.H==2.f*Bag1080.H);
 assert(Bag4K.Hit(Bag4K.X+Bag4K.W*.5f,Bag4K.Y+Bag4K.H*.5f));
 assert(!Bag4K.Hit(Bag4K.X+Bag4K.W,Bag4K.Y));
 assert(!ResolveBagButton(319,240).Valid);
 assert(!ResolveBagButton(320,303).Valid);
 assert(FormatAmount(0)=="0");
 assert(FormatAmount(999)=="999");
 assert(FormatAmount(1000)=="1,000");
 assert(FormatAmount(99999999)=="99,999,999");
 assert(FormatAmount(100000000)=="100,000,000");
 assert(FormatAmount(std::numeric_limits<std::int64_t>::min())=="-9,223,372,036,854,775,808");
 assert(FormatAmount(std::numeric_limits<std::int64_t>::max())=="9,223,372,036,854,775,807");
 const float widths[Count]={140,60,35,35,120};
 auto wide=Resolve(widths,18,550,26,.78f,true);
 assert(wide.Valid && !wide.PrefixAbove && wide.Scale==.78f);
 assert(wide.Spacing==Gap);
 auto cramped=Resolve(widths,18,170,18,.78f,false);
 assert(cramped.Valid && cramped.Spacing==CompactGap);
 assert(cramped.Scale>170.f/(60+35+35+120+3*Gap));
 const float noPrefix[Count]={std::numeric_limits<float>::quiet_NaN(),60,35,35,120};
 auto ignored=Resolve(noPrefix,18,170,18,.78f,false);
 assert(ignored.Valid && ignored.Width==cramped.Width);
 assert(!Resolve(noPrefix,18,170,18,.78f,true).Valid);
 auto narrow=Resolve(widths,18,245,30,.78f,true);
 assert(narrow.Valid && narrow.PrefixAbove && narrow.Y[0]<narrow.Y[1]);
 for(int w=100;w<=800;w+=5) for(int h=10;h<=40;h+=2)
  for(bool prefix:{false,true}){
   auto p=Resolve(widths,18,float(w),float(h),.86f,prefix);
   assert(p.Valid && p.Width<=w+.001f && p.Height<=h+.001f);
   assert(p.Spacing==Gap || p.Spacing==CompactGap);
   for(int i=1;i<Count;++i){
    assert(p.Y[i]==p.Y[1]);
    assert(p.X[i]+widths[i]*p.Scale<=w+.001f);
    if(i>1)assert(p.X[i]>=p.X[i-1]+widths[i-1]*p.Scale);
   }
  }
 assert(!Resolve(widths,18,0,30,.78f,true).Valid);
 assert(!Resolve(widths,18,300,std::numeric_limits<float>::infinity(),.78f,true).Valid);
 const float bad[Count]={0,20,-1,20,30};
 assert(!Resolve(bad,18,300,26,.78f,false).Valid);
}
"""
        code = "#include <initializer_list>\n" + code
        with tempfile.TemporaryDirectory() as temp:
            source = pathlib.Path(temp) / "currency_layout.cpp"
            binary = pathlib.Path(temp) / "currency_layout"
            source.write_text(code)
            subprocess.run([compiler, "-std=c++17", "-I", str(SRC), str(source), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)

    def test_wallet_displays_salvage_next_to_coins(self):
        hero = HERO.read_text()
        hud = HERO.with_name("MoonfallCombatHUD.cpp").read_text()
        wallet = hero.split("FString AMoonfallHeroPawn::GetWalletText() const", 1)[1].split("\n}", 1)[0]
        self.assertIn('TEXT("%sg %ss %sc | Salvage %s")', wallet)
        self.assertIn("FormatAmount(Wallet.LooseCopper())", wallet)
        self.assertIn("FormatAmount(Salvage)", wallet)
        self.assertIn("if(Hero->bResidentMerchantMenu)DrawCurrencyStrip(", hud)
        self.assertIn("DrawCurrencyStrip(Left+18.f,Top+PanelHeight-17.f", hud)
        for token in ('TEXT("Bag %d free")', 'TEXT("Bag full (0 free)")', 'TEXT("Bag over capacity")', 'TEXT("Bag unavailable")'):
            self.assertIn(token, hud)
        self.assertIn("Hero->BagCapacity-BagCount", hud)
        self.assertIn("if(bRightAlign)X+=FMath::Max(0.f,Width-Layout.Width);", hud)
        self.assertIn("MoonfallMoney::BagSpaceStatus(BagCount,Hero->BagCapacity)", hud)
        strip = hud.split("const auto DrawCurrencyStrip=", 1)[1].split("// Shared, fixed-cost panel frame", 1)[0]
        for token in ('TEXT("g")', 'TEXT("s")', 'TEXT("c")', 'TEXT("Salvage ")',
                      "FormatAmount(Wallet.Gold())", "FormatAmount(Hero->Salvage)",
                      "GetTextSize(*Labels[I]", "MoonfallCurrencyLayout::Resolve(", "DrawText(*Labels[I],Colors[I]"):
            self.assertIn(token, strip)
        self.assertIn("X+Layout.X[I],Y+Layout.Y[I]", strip)
        refresh = strip.split("if(!bCurrencyLabelsCached||CachedCurrencyCopper!=Wallet.Copper||CachedCurrencySalvage!=Hero->Salvage)", 1)[1].split("const FString* Labels[]", 1)[0]
        self.assertEqual(refresh.count("FormatAmount("), 4)
        self.assertIn("CachedCurrencyCopper=Wallet.Copper;", refresh)
        self.assertIn("CachedCurrencySalvage=Hero->Salvage;", refresh)
        self.assertIn("bCurrencyLabelsCached=true;", refresh)
        self.assertNotIn("FormatAmount(", strip.split("const FString* Labels[]", 1)[1])
        self.assertIn("FString CachedCurrencyLabels[4];", HUD.with_suffix(".h").read_text())
        self.assertIn("bCurrencyMetricsCached=false;", refresh)
        metrics = strip.split("if(!bCurrencyMetricsCached||CachedCurrencyFont.Get()!=Font||", 1)[1].split("if(!bCurrencyMetricsCached)return;", 1)[0]
        self.assertIn("CachedCurrencyViewport!=Viewport||CachedCurrencyPrefix!=Prefix", metrics)
        self.assertIn("GetTextSize(*Labels[I],CachedCurrencyWidths[I],LabelHeight,Font,1.f)", metrics)
        self.assertIn("CachedCurrencyFont=Font;", metrics)
        self.assertIn("CachedCurrencyViewport=Viewport;", metrics)
        self.assertIn("CachedCurrencyPrefix=Prefix;", metrics)
        self.assertIn("FMath::IsFinite(CachedCurrencyWidths[I])", metrics)
        self.assertEqual(strip.count("GetTextSize("), 1)
        self.assertIn("MoonfallCurrencyLayout::Resolve(CachedCurrencyWidths,CachedCurrencyTextHeight", strip)
        self.assertIn("Y+Layout.Y[I],Font,Layout.Scale", strip)
        self.assertIn("BagText(GetBagCurrencyLabel(),GetBagTint(),Left+18.f,Top+60.f", hud)
        self.assertIn('FString(TEXT("B: "))+GetBagCurrencyLabel()', hud)
        self.assertIn("MoonfallCurrencyLayout::ResolveBagButton(Canvas->SizeX,Canvas->SizeY)", hud)
        self.assertIn("DrawHoverFrame(BagButton.X,BagButton.Y,BagButton.W,BagButton.H)", hud)
        self.assertIn("PC->bShowMouseCursor&&PC->GetMousePosition(X,Y)", hero)
        self.assertIn("MoonfallCurrencyLayout::ResolveBagButton(W,H).Hit(X,Y)", hero)
        self.assertIn('ActionName="BackpackPointer",Key=F10', (ROOT / "MoonfallUnreal" / "Config" / "DefaultInput.ini").read_text())
        self.assertIn("!Pointer->IsInputKeyDown(EKeys::F10)", hero)
        self.assertIn("!Pointer->bShowMouseCursor||!MoonfallCurrencyLayout::ResolveBagButton(PointerW,PointerH).Valid", hero)
        for signature, marker in (
            ("ToggleAtlas()", "bAtlasOpen = !bAtlasOpen;"),
            ("ToggleInventory()", "bInventoryOpen = !bInventoryOpen;"),
            ("OpenOptions()", "bOptionsOpen = !bOptionsOpen;"),
            ("ToggleTalentWeb()", "bTalentWebOpen=true;"),
            ("OpenFocusedResidentContext()", "FocusedResident = Resident;"),
            ("CastRightMouse()", "FocusedResident = Resident;"),
            ("RespawnAtCheckpoint()", "DefeatElapsedSeconds = 0.f;"),
        ):
            body = hero.split("void AMoonfallHeroPawn::" + signature, 1)[1].split("\n}", 1)[0]
            self.assertLess(body.index("ReleaseBackpackPointer();"), body.index(marker))
        damage = hero.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(", 1)[1].split("\n}", 1)[0]
        defeat = damage.split("if (Health <= 0.f) {", 1)[1]
        self.assertLess(defeat.index("ReleaseBackpackPointer();"), defeat.index("CloseResidentContext();"))
        self.assertIn("if (BackpackPointerOwner.IsValid()) return;", hero)
        self.assertIn("Fishing.Stage==MoonfallFishing::EStage::Idle&&!FishingPointerOwner.IsValid()", hero)
        self.assertIn('TEXT(" | F10")', hud)
        release = hero.split("void AMoonfallHeroPawn::ReleaseBackpackPointer()", 1)[1].split("\n}", 1)[0]
        self.assertLess(release.index("BackpackPointerOwner.Reset()"), release.index("PC->SetInputMode(FInputModeGameOnly())"))
        self.assertIn("PC->GetPawn()!=this", release)
        click = hero.split("void AMoonfallHeroPawn::ResidentContextMouseClick()", 1)[1].split("\n}", 1)[0]
        self.assertLess(click.index("if(BackpackPointerOwner.IsValid())return;"), click.index("RightHandAction();", click.index("if(BackpackPointerOwner.IsValid())return;")))
        self.assertNotIn("DrawCurrencyStrip(CurrencyX,", hud)
        self.assertNotIn("DrawText(BagWarning,", hud)
        self.assertIn("PanelWidth-36.f,15.f,0.78f,FString(),true", hud)
        self.assertNotIn('TEXT("Gear W:%d A:%d C:%d | Salvage %d | Bag %d")', hud)
        self.assertNotIn('TEXT("%s | %d-%d/%d | %d S")', hud)

    def test_merchant_transactions_reject_active_world_save(self):
        hero = HERO.read_text()
        for signature, mutation in (
            ("SellMerchantItem()", "InventoryItemCodes.RemoveAt(Index)"),
            ("BuyMerchantItem()", "InventoryItemCodes.Add(Code)"),
            ("ConfirmBagUpgrade()", "BagCapacity+=MoonfallMoney::BagStep"),
            ("CanTransferVaultItem() const", "const auto& Source="),
        ):
            body = hero.split("bool AMoonfallHeroPawn::" + signature, 1)[1].split("\n}", 1)[0]
            self.assertLess(body.index("bWorldProgressSaveInProgress"), body.index(mutation))
        for signature in ("IsMerchantConfirmationCurrent() const", "IsBagUpgradeConfirmationCurrent() const"):
            body = hero.split("bool AMoonfallHeroPawn::" + signature, 1)[1].split("\n}", 1)[0]
            self.assertIn("if(bWorldProgressSaveInProgress||", body)
        vault = hero.split("bool AMoonfallHeroPawn::ChooseVaultAction(", 1)[1].split("\n}", 1)[0]
        self.assertLess(vault.index("if(!CanTransferVaultItem())"), vault.index("Destination.Add(Code)"))

    def test_salvage_capacity_hint_shares_transaction_reward(self):
        hero = HERO.read_text()
        hud = HERO.with_name("MoonfallCombatHUD.cpp").read_text()
        hint = hero.split("bool AMoonfallHeroPawn::IsInventorySalvagePayoutCapped(", 1)[1].split(
            "bool AMoonfallHeroPawn::SalvageInventoryItem(", 1)[0]
        self.assertIn("InventorySalvageReward(InventoryItemCodes[InventoryIndex])", hint)
        self.assertIn("Reward>0&&Reward>InventorySalvageCap-Salvage", hint)
        salvage = hero.split("bool AMoonfallHeroPawn::SalvageInventoryItem(", 1)[1].split(
            "bool AMoonfallHeroPawn::UpgradeInventoryItem(", 1)[0]
        self.assertIn("InventorySalvageReward(Code)", salvage)
        self.assertIn("bAdvisorHasSelection&&Hero->IsInventorySalvagePayoutCapped(Selected)", hud)
        self.assertIn("SALVAGE CAP: ITEM KEPT", hud)

    def test_salvage_rejects_truncated_rewards_before_removing_items(self):
        hero = HERO.read_text()
        salvage = hero.split("bool AMoonfallHeroPawn::SalvageInventoryItem(", 1)[1].split(
            "bool AMoonfallHeroPawn::UpgradeInventoryItem(", 1)[0]
        cap = salvage.index("if (SalvageReward <= 0 || SalvageReward > MaxSalvage - Salvage) return false;")
        self.assertLess(salvage.index("if (Salvage < 0 || Salvage > MaxSalvage"), cap)
        self.assertLess(cap, salvage.index("Salvage = PreviousSalvage + SalvageReward;"))
        self.assertLess(cap, salvage.index("InventoryItemCodes.RemoveAt(InventoryIndex);"))
        self.assertIn("InventoryItemCodes.Insert(Code,InventoryIndex);", salvage)
        self.assertIn("Salvage=PreviousSalvage;", salvage)

    def test_direct_gear_mutations_reject_competing_menu_owners(self):
        hero = HERO.read_text()
        for return_type, method, mutation in (
            ("bool", "SalvageInventoryItem", "InventoryItemCodes.RemoveAt"),
            ("bool", "EquipInventoryItemWithPreviousTier", "*EquippedCode = Code;"),
            ("int32", "EquipBestInventoryUpgrades", "OnBestLoadoutEquipped("),
        ):
            with self.subTest(method=method):
                body = hero.split(f"{return_type} AMoonfallHeroPawn::{method}(", 1)[1].split("\n}", 1)[0]
                before_mutation = body.split(mutation, 1)[0]
                self.assertIn(mutation, body)
                for guard in ("bTalentWebOpen", "FocusedResident.IsValid()",
                              "bAtlasOpen", "bResidentContextOpen",
                              "bCharacterStatsOpen", "bSpellBookOpen",
                              "!FMath::IsFinite(Health)"):
                    self.assertIn(guard, before_mutation)

    def test_wow_style_combat_equipment_swaps_are_weapon_only(self):
        hero = HERO.read_text()
        best = hero.split("int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades()", 1)[1].split("\n}", 1)[0]
        equip = hero.split("bool AMoonfallHeroPawn::EquipInventoryItemWithPreviousTier(", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (Slot != 0 && IsRecentlyInCombatForAmbientAI()) continue;", best)
        self.assertLess(best.index("if (Slot != 0 && IsRecentlyInCombatForAmbientAI())"),
                        best.index("EquipInventoryItem(Index)"))
        self.assertIn("if (SlotIndex != 0 && IsRecentlyInCombatForAmbientAI()) return false;", equip)
        self.assertLess(equip.index("if (SlotIndex != 0 && IsRecentlyInCombatForAmbientAI())"),
                        equip.index("*EquippedCode = Code;"))
        self.assertIn("Health < 0.f", best)
        self.assertIn("!FMath::IsFinite(Health)", best)
        self.assertNotIn("Health / MaxHealth", best)

    def test_equip_best_reentry_and_callback_changes_are_safe(self):
        hero = HERO.read_text()
        best = hero.split("int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades()", 1)[1].split("\n}", 1)[0]
        self.assertIn("bEquipmentCraftInProgress || bEquipBestInProgress || bWorldProgressLoadInProgress", best)
        self.assertLess(best.index("TGuardValue<bool> BatchGuard"), best.index("EquipInventoryItem(Index)"))
        self.assertLess(best.index("GetEquipmentSlotCode(Slot) != EquippedCodes[Slot]"), best.index("EquipInventoryItem(Index)"))
        self.assertIn("InventoryItemCodes[Index] != Plan.Codes[Slot]", best)
        self.assertIn("if (IsValid(this) && !IsActorBeingDestroyed()) OnBestLoadoutEquipped", best)

    def test_defeated_gear_swaps_preserve_zero_hp_and_checkpoint_ownership(self):
        hero = HERO.read_text()
        equip = hero.split("bool AMoonfallHeroPawn::EquipInventoryItemWithPreviousTier(", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (Health == 0.f) DefeatedEquipmentSelection[SlotIndex] = Code;", equip)
        self.assertIn("if (Health > 0.f) Health = FMath::Clamp", equip)
        self.assertIn("else Health = 0.f;", equip)
        defeat = hero.split("// Give players unlimited time to select equipment while defeated.", 1)[1].split("UpdateNativeFinisher", 1)[0]
        self.assertIn("if (!bInventoryOpen) {", defeat)
        self.assertIn("if(!FMath::IsFinite(DefeatElapsedSeconds)||DefeatElapsedSeconds<0.f)DefeatElapsedSeconds=0.f;", defeat)
        self.assertIn("DefeatElapsedSeconds=FMath::Min(3.f,DefeatElapsedSeconds+SafeTimerDelta);", defeat)
        self.assertLess(defeat.index("if (!bInventoryOpen) {"), defeat.index("DefeatElapsedSeconds=FMath::Min"))
        self.assertIn("if (DefeatElapsedSeconds >= 3.f) RespawnAtCheckpoint();", defeat)
        self.assertIn("if (Health == 0.f && bInventoryOpen) { ToggleInventory(); return; }", hero)
        for slot in range(3):
            self.assertIn(f"InventoryItemCodes.Contains(DefeatedEquipmentSelection[{slot}])", hero)
        self.assertIn("for (int32& Code : DefeatedEquipmentSelection) Code = 0;", hero)
        save = hero.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (Health <= 0.f || !GetWorld()", save)

    def test_crafting_mutations_reject_other_inventory_pages(self):
        # Direct C++/Blueprint callers must obey the same modal safety rules
        # as input wrappers, without spending salvage while another page owns UI.
        hero = HERO.read_text()
        for method in ("UpgradeInventoryItem", "ReforgeInventoryItemAffix",
                       "AscendInventoryItemRarity"):
            with self.subTest(method=method):
                body = hero.split("bool AMoonfallHeroPawn::" + method + "(", 1)[1].split("\n}", 1)[0]
                self.assertIn("!bInventoryOpen || bCharacterStatsOpen || bSpellBookOpen", body)
                self.assertIn("|| bOptionsOpen || Health <= 0.f", body)
                self.assertLess(body.index("bSpellBookOpen"), body.index("InventoryItemCodes[InventoryIndex]"))

if __name__ == "__main__":
    unittest.main()
