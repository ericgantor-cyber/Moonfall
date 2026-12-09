"""Executable C++17 tutorial/practice policy and UE5 action-integration regressions."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

SRC = Path(__file__).resolve().parents[1] / "MoonfallUnreal" / "Source" / "MoonfallUnreal"


class FirstlightTrainingTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.hero = (SRC / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
        cls.hero_h = (SRC / "MoonfallHeroPawn.h").read_text(encoding="utf-8")
        cls.enemy = (SRC / "MoonfallEnemy.cpp").read_text(encoding="utf-8")
        cls.hud = (SRC / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")

    def test_cplusplus17_policy_behaviour(self):
        compiler = shutil.which("g++") or shutil.which("clang++")
        if not compiler:
            self.skipTest("C++17 compiler unavailable")
        code = r'''
#include "MoonfallFirstlightTutorial.h"
#include "MoonfallPracticeAI.h"
#include <cassert>
#include <limits>
using namespace MoonfallFirstlightTutorial;
int main() {
 FProgress p;
 assert(p.Count()==0 && p.Next()==EAction::DiscoverShrine && !p.Finished());
 assert(p.Mark(EAction::SwingSword) && !p.Mark(EAction::SwingSword));
 assert(p.Mark(EAction::PerformDodge) && p.Count()==2);
 assert(!p.Mark(EAction::Complete) && !p.Has(EAction::Complete));
 assert(p.Next()==EAction::DiscoverShrine);
 assert(p.Mark(EAction::DiscoverShrine) && p.Mark(EAction::SpeakToGuide));
 assert(p.Mark(EAction::OpenSpellbook));
 assert(p.Finished() && p.Count()==5 && !p.Mark(EAction::OpenSpellbook));
 assert(CanPresentSage(false,true));
 std::uint64_t Encounters=0;
 assert(!RecordSageEncounter(Encounters,0,0,1.f,false));
 assert(!RecordSageEncounter(Encounters,0,0,0.f,true));
 assert(!RecordSageEncounter(Encounters,0,0,std::numeric_limits<float>::infinity(),true));
 assert(!RecordSageEncounter(Encounters,-1,0,1.f,true));
 assert(!RecordSageEncounter(Encounters,12,0,1.f,true));
 assert(!RecordSageEncounter(Encounters,0,3,1.f,true));
 for(int Race=0;Race<12;++Race)for(int Threat=0;Threat<3;++Threat){
  assert(RecordSageEncounter(Encounters,Race,Threat,1.f,true));
  assert(!RecordSageEncounter(Encounters,Race,Threat,1.f,true));
 }
 assert(Encounters==SageEncounterMask);
 for(int Threat=0;Threat<3;++Threat)assert(SageEncounterCount(Encounters,Threat)==12);
 assert(!SageEncounterValid(std::uint64_t{1}<<36));
 assert(SageEncounterCount(std::uint64_t{1}<<36,0)==0);
 unsigned Memory=0u;
 assert(!RecordSageDiscovery(Memory,0,0,0.f,true));
 assert(!RecordSageDiscovery(Memory,0,0,5.f,false));
 assert(!RecordSageDiscovery(Memory,3,1,5.f,true));
 assert(!RecordSageDiscovery(Memory,-1,0,5.f,true));
 assert(!RecordSageDiscovery(Memory,0,11,5.f,true));
 { unsigned Extra=0; for(int R=7;R<=10;++R){
    assert(SageReactionBit(R)==0);
    unsigned Fresh=0; assert(RecordSageDiscovery(Fresh,0,R,5.f,true));
    assert(Fresh==SageSchoolBit(0));
    assert(!RecordSageDiscovery(Extra,3,R,5.f,true));
 } }
 assert(!RecordSageDiscovery(Memory,0,0,std::numeric_limits<float>::infinity(),true));
 for(int I=0;I<6;++I){
  assert(RecordSageDiscovery(Memory,I,0,1.f,true));
  assert(!RecordSageDiscovery(Memory,I,0,1.f,true));
 }
 for(int R=1;R<=6;++R)assert(RecordSageDiscovery(Memory,0,R,1.f,true));
 assert(SageDiscoveryCount(Memory,false)==6&&SageDiscoveryCount(Memory,true)==6);
 assert(Memory==SageDiscoveryMask&&SageDiscoveryValid(Memory));
 assert(!RecordSageDiscovery(Memory,0,1,1.f,true));
 unsigned Bad=1u<<12;
 assert(!SageDiscoveryValid(Bad)&&!RecordSageDiscovery(Bad,0,0,1.f,true));
 assert(Bad==(1u<<12));

 assert(!CanPresentSage(true,true) && !CanPresentSage(false,false));
 assert(SageResearch(0,0,0,0,0).ArchiveRank==1);
 assert(SageResearch(60,6,30,6,6).ArchiveRank==10);
 assert(SageResearch(60,6,30,6,6).Stage==ESageStage::Sovereign);
 assert(SageResearch(6,0,0,0,0).Stage==ESageStage::Awakened);
 assert(SageResearch(18,0,3,0,0).Stage==ESageStage::Oracle);
 assert(SageResearch(25,2,10,2,0).Stage==ESageStage::Wisdom);
 assert(!SageResearch(60,5,30,6,6).Valid);
 assert(!SageResearch(60,6,29,6,6).Valid);
 assert(!SageResearch(0,0,0,1,0).Valid);
 for(int RankSum=0;RankSum<=60;++RankSum)
 for(int Mastered=0;Mastered<=6;++Mastered)
 for(int Bosses=0;Bosses<=30;++Bosses)
 for(int Hidden=0;Hidden<=6;++Hidden)
 for(int Ultimate=0;Ultimate<=6;++Ultimate){
  const auto R=SageResearch(RankSum,Mastered,Bosses,Hidden,Ultimate);
  if(!R.Valid)continue;
  assert(R.Knowledge>=0 && R.Knowledge<=168);
  assert(R.ArchiveRank>=1 && R.ArchiveRank<=10);
  assert(R.ArchiveRank==10 ? R.Knowledge==168 : R.Knowledge<168);
  assert((R.Stage==ESageStage::Sovereign)==(Mastered==6&&Ultimate==6&&Bosses==30));
 }

 assert(MoonfallPracticeAI::PatternFor(1)==0);
 assert(MoonfallPracticeAI::PatternFor(2)==2);
 assert(MoonfallPracticeAI::ReadableWindup(.38f,1)>=1.10f);
 assert(MoonfallPracticeAI::ReadableWindup(.65f,2)>=1.35f);
 assert(MoonfallPracticeAI::NonLethalDamage(200.f,5.f)<=1.5f);
 assert(MoonfallPracticeAI::NonLethalDamage(200.f,1.2f)<=.20001f);
 assert(MoonfallPracticeAI::NonLethalDamage(200.f,1.f)==0.f);
 assert(MoonfallPracticeAI::NonLethalDamage(200.f,-1.f)==0.f);
 assert(MoonfallPracticeAI::NonLethalDamage(
     std::numeric_limits<float>::infinity(),2.f)==0.f);
 assert(MoonfallPracticeAI::NonLethalDamage(
     2.f,std::numeric_limits<float>::quiet_NaN())==0.f);
 return 0;
}
'''
        with tempfile.TemporaryDirectory() as d:
            source=Path(d)/"training.cpp"
            exe=Path(d)/"training"
            source.write_text(code,encoding="utf-8")
            subprocess.run([compiler,"-std=c++17","-Wall","-Wextra","-Werror",
                "-I",str(SRC),str(source),"-o",str(exe)],
                check=True,text=True,capture_output=True)
            subprocess.run([str(exe)],check=True,text=True,capture_output=True)

    def test_sage_encounter_archive_persists_without_live_advice(self):
        self.assertIn("RecordSageEncounter(SageEncounterBits,Enemy->RaceId,",self.hero)
        self.assertIn("Save->SageEncounterBits=static_cast<int64>(SageEncounterBits);",self.hero)
        self.assertIn("IsMasteryCheckpointPreview()&&Save->SageEncounterBits!=0",self.hero)
        self.assertIn("else SageEncounterBits|=static_cast<std::uint64_t>(Save->SageEncounterBits);",self.hero)
        self.assertIn("STUDIED: ORDINARY %d/12 | ELITE %d/12 | BOSS %d/12",self.hud)

    def test_sage_discoveries_preserve_campaign_and_preview_isolation(self):
        self.assertIn("Save->SageDiscoveryBits=static_cast<int32>(SageDiscoveryBits);",self.hero)
        self.assertIn("IsMasteryCheckpointPreview()&&Save->SageDiscoveryBits!=0",self.hero)
        self.assertIn("else SageDiscoveryBits|=static_cast<unsigned>(Save->SageDiscoveryBits);",self.hero)
        self.assertIn("RecordSageDiscovery(School,Reaction>1.f?static_cast<int32>(ReactionKind):0,ActualSpellDamage);",self.hero)
        self.assertIn("if(bCombat)RecordSageDiscovery(3,0,Health-Before);",self.hero)

    def test_sage_archive_is_read_only_and_combat_silent(self):
        archive = self.hud.split("// Read-only Moon Sage archive:",1)[1].split("const bool bCanEquip=",1)[0]
        self.assertIn("HasSageDetails(Book)",archive)
        self.assertIn("CanPresentSage(Hero->IsRecentlyInCombatForAmbientAI()",archive)
        self.assertIn("GetElementMasteryRank(I)",archive)
        self.assertIn("GetDefeatedDungeonBossCount",archive)
        self.assertIn("SageResearch(",archive)
        for forbidden in ("TryCast(", "TakeSpellDamage(", "SaveWorldProgress(", "TActorIterator", "SetTimer(", "ApplyMoonfallDamage("):
            self.assertNotIn(forbidden,archive)

    def test_tutorial_only_new_players_near_sanctuary(self):
        self.assertIn("MoonfallFirstlightTutorial::FProgress FirstlightTutorial;",self.hero_h)
        mark=self.hero.split("void AMoonfallHeroPawn::RecordFirstlightAction(",1)[1].split(
            "bool AMoonfallHeroPawn::IsNearStartingSanctuary()",1)[0]
        self.assertIn("bStartingSanctuaryPlaced && IsNearStartingSanctuary()",mark)
        self.assertIn("FirstlightTutorial.Mark(Action);",mark)
        self.assertNotIn("SaveWorldProgress",mark)

    def test_shrine_and_guide_only_accepted_events(self):
        discover=self.hero.split("bool AMoonfallHeroPawn::DiscoverShrine(",1)[1].split(
            "int32 AMoonfallHeroPawn::GetDungeonTreasureState(",1)[0]
        self.assertIn('Shrine->ShrineId == FName(TEXT("sanctuary_firstlight"))',discover)
        self.assertLess(discover.index("if (!SaveWorldProgress()) {"),
                        discover.index("RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::DiscoverShrine);"))
        self.assertEqual(self.hero.count(
            "RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::SpeakToGuide);"),2)
        for opening,closing in (
            ("void AMoonfallHeroPawn::OpenFocusedResidentContext()",
             "void AMoonfallHeroPawn::CastRightMouse()"),
            ("void AMoonfallHeroPawn::CastRightMouse()",
             "void AMoonfallHeroPawn::ReleaseInventoryPointer()")):
            context=self.hero.split(opening,1)[1].split(closing,1)[0]
            self.assertIn("OnResidentContextOpened(",context)
            self.assertNotIn("RecordFirstlightAction(",context)
        # Only a successful Talk action earns the lesson, including the
        # existing direct-talk API used by controller or external UI.
        direct=self.hero.split("void AMoonfallHeroPawn::TalkToNearestNPC()",1)[1].split(
            "void AMoonfallHeroPawn::InteractWithNearestResidentQuest()",1)[0]
        self.assertIn("Resident->CanHeroInteract(this) && Resident->TryTalk(this)",direct)
        self.assertIn('Resident->ResidentId == FName(TEXT("CrossroadsGuide"))',direct)
        self.assertIn("RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::SpeakToGuide);",direct)
        choice=self.hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(int32 Choice)",1)[1].split(
            "// Bounded, persistent faction relationship API.",1)[0]
        self.assertIn("if (Choice == 0) {",choice)
        self.assertLess(choice.index("if (!Resident->TryTalk(this)) return false;"),
                        choice.index("RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::SpeakToGuide);"))
        self.assertLess(choice.index("RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::SpeakToGuide);"),
                        choice.index("ResidentFeedbackMessage = Resident->LastSpokenLine.ToString();"))

    def test_swing_dodge_and_grimoire_are_actual_actions(self):
        melee=self.hero.split("void AMoonfallHeroPawn::MeleeAttack()",1)[1].split(
            "void AMoonfallHeroPawn::BreakGuard()",1)[0]
        self.assertLess(melee.index("Stamina = FMath::Clamp(Stamina - Cost"),
                        melee.index("RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::SwingSword);"))
        dodge=self.hero.split("void AMoonfallHeroPawn::Dodge()",1)[1].split(
            "void AMoonfallHeroPawn::RewardPerfectDodge()",1)[0]
        self.assertLess(dodge.index("LaunchCharacter("),
                        dodge.index("RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::PerformDodge);"))
        book=self.hero.split("void AMoonfallHeroPawn::ToggleSpellBook()",1)[1].split(
            "bool AMoonfallHeroPawn::EquipSpellBookSelection(",1)[0]
        self.assertIn("if (bSpellBookOpen) {",book)
        self.assertIn("RecordFirstlightAction(MoonfallFirstlightTutorial::EAction::OpenSpellbook);",book)

    def test_hud_never_blocks_quests_or_requires_tutorial(self):
        tracker=self.hud.split("// World-wide quest tracker,",1)[1].split(
            "// Compact circular resource HUD",1)[0]
        for phrase in ("Hero->FirstlightTutorial.Next()","Hero->FirstlightTutorial.Count()",
                       "Hero->bStartingSanctuaryPlaced","OPTIONAL:",
                       "FIRST STEPS %u/5", "right-click / D-pad Up, then Talk",
                       "left-click / RT","Open Spell Book (P / Select then Y)",
                       "Dodge (Q / Pad B) near northern practice sentries",
                       "FOUND %d/30  |  BOSSES %d/30  |  REGIONS %d/6"):
            self.assertIn(phrase,tracker)
        for costly in ("TActorIterator","OpenLevel","GetAllActorsOfClass"):
            self.assertNotIn(costly,tracker)

    def test_training_ai_limits_and_no_extra_world_scans(self):
        e=self.enemy
        self.assertIn('#include "MoonfallPracticeAI.h"',e)
        self.assertIn('const bool bSanctuaryPractice = ActorHasTag(PracticeSimulationTag);',e)
        far=e.split("if (bSanctuaryPractice && Distance > 450.f) {",1)[1].split(
            "// Far-away enemies use a slower think rate",1)[0]
        for required in ("LockedAttackDirection = FVector::ZeroVector;",
                         "bCanSeeHero = false;","AttackTellMarker->SetVisibility(false);",
                         "MoonfallPracticeAI::ReapproachDelay",
                         "MoonfallPracticeAI::IdleTickSeconds","return;"):
            self.assertIn(required,far)
        self.assertNotIn("TActorIterator",far)
        self.assertIn("if (!bBoss && !bSanctuaryPractice && (!bElite || bDungeonRole)) {",e)
        selected=e.split("const int32 PatternCount =",1)[1].split(
            "WindupEndsAt = Now + CurrentWindup;",1)[0]
        for value in ("MoonfallPracticeAI::PatternFor(AttackSequence)",
                      "MoonfallPracticeAI::ReadableWindup(CurrentWindup, AttackSequence)",
                      "CurrentAttackMultiplier = FMath::Min(CurrentAttackMultiplier, 1.f)"):
            self.assertIn(value,selected)

    def test_nonlethal_training_keeps_existing_damage_and_parry_path(self):
        strike=self.enemy
        part=strike.split("const float IncomingAttackDamage = AttackDamage *",1)[1].split(
            "const bool bPerfectDodge =",1)[0]
        self.assertIn("const float EffectiveAttackDamage = bSanctuaryPractice",part)
        self.assertIn("MoonfallPracticeAI::NonLethalDamage(IncomingAttackDamage, Hero->Health)",part)
        self.assertIn("const bool bRelicContact=bDivineSignatureActive&&bCommittedRelicSurge;",strike)
        self.assertIn("bCommittedRelicSurge=Surge.Active&&!bSanctuaryPractice;",strike)
        self.assertIn(": IncomingAttackDamage;",part)
        self.assertIn("Hero->TryRewardPerfectDodge();",strike)
        self.assertRegex(strike, r"Hero->ApplyMoonfallDamageFromMeasured\(EffectiveAttackDamage, GetActorLocation\(\), ActualDamage,bRelicContact(?:,RelicProfile(?:,&GuardFeedback)?)?\)")
        self.assertIn("Hero->ApplyMoonfallDodgeOnlyDamageFromMeasured(EffectiveAttackDamage, GetActorLocation(), ActualDamage)",strike)


if __name__=="__main__":
    unittest.main()
