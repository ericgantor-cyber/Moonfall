"""Engine-free region weather, encounter and citizen schedule policy tests."""
from pathlib import Path
import shutil, subprocess, tempfile, unittest
SRC=Path(__file__).resolve().parents[1]/"MoonfallUnreal"/"Source"/"MoonfallUnreal"
class LivingWorldPolicyTests(unittest.TestCase):
    def test_civic_growth_save_validation_and_initial_restore(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        writer=hero.split("bool AMoonfallHeroPawn::SaveWorldProgress()",1)[1].split("bool AMoonfallHeroPawn::LoadWorldProgress()",1)[0]
        reader=hero.split("bool AMoonfallHeroPawn::LoadWorldProgress()",1)[1].split("void AMoonfallHeroPawn::RespawnAtCheckpoint()",1)[0]
        for token in ("CivicGrowthVersion=0","CivicGrowthRecords","CivicGrowthSavedUtc=0"):
            self.assertIn(token,save)
        self.assertLess(writer.index("CaptureCivicGrowth"),writer.index("SaveGameToSlot"))
        self.assertIn("if(bSaved&&IsValid(CivicMode))CivicMode->MarkCivicGrowthInitialized(Save->CivicGrowthSavedUtc)",writer)
        self.assertLess(reader.index("MoonfallWorldCivic::ValidRecord(Record,Save->CivicGrowthVersion)"),reader.index("TeleportTo(SavedCheckpoint"))
        self.assertLess(reader.index("OnHealthChanged(Health, MaxHealth)"),reader.index("CivicMode->RestoreCivicGrowth"))
        self.assertIn("if(!bWorldProgressInitialized&&!IsMasteryCheckpointPreview()&&GetNetMode()==NM_Standalone)",reader)
        restore=mode.split("void AMoonfallUnrealGameMode::RestoreCivicGrowth(",1)[1].split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[0]
        self.assertIn("bCivicGrowthInitialized",restore)
        self.assertIn("MoonfallWorldCivic::CatchUp",restore)
        self.assertLess(restore.index("MoonfallWorldCivic::ValidRecord(Record,Version)"),restore.index("WorldCivic=Network;"))
        self.assertIn("LastCivicGrowthPhase=",restore)
        self.assertIn("bCivicGrowthInitialized=true",restore)

    def test_civic_construction_is_bounded_and_independent(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        visual=arena.split("void AMoonfallArena::UpdateCivicConstruction(",1)[1].split("void AMoonfallArena::UpdateWaystationWelfare(",1)[0]
        for token in ("CivicPieceIndex", "CivicConstructionPose", "AppliedCivicConstruction[Zone]==Tier", "UpdateInstanceTransform", "ConstructionPieceVisible(Tier,Lot,Piece)"):
            self.assertIn(token,visual)
        for forbidden in ("SpawnActor","NewObject","SetTimer","Hero->","AddInstance","RemoveInstance"):
            self.assertNotIn(forbidden,visual)
        self.assertIn("RegionalCivicConstruction->SetCollisionEnabled(ECollisionEnabled::NoCollision)",arena)
        self.assertIn("RegionalCivicConstruction->SetCanEverAffectNavigation(false)",arena)
        self.assertLess(mode.index("LivingArena->UpdateCivicConstruction(this)"),mode.index("if (!bHeroReady) return;"))
        self.assertIn("HOUSEHOLDS %d/%d",arena)

    def test_civic_household_migration_persists_and_refreshes_text_only(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        self.assertIn("WorldCivic=Network;",mode)
        self.assertIn("WorldCivic=MoonfallWorldCivic::Step(WorldCivic,Conditions)",mode)
        self.assertIn("Save->CivicGrowthVersion=MoonfallWorldCivic::SaveVersion",hero)
        self.assertIn("MoonfallWorldCivic::ValidRecordCount(Save->CivicGrowthVersion,Save->CivicGrowthRecords.Num())",hero)
        self.assertIn("MoonfallWorldCivic::Decode(Records[Z],Version)",mode)
        self.assertIn("AppliedWaystationHouseholds[Zone]==Households",arena)
        self.assertIn("AppliedWaystationHouseholds[Zone]=Households",arena)

    def test_autonomous_civic_growth_runs_without_hero(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        header=(SRC/"MoonfallArena.h").read_text()
        civic=mode.split("const int32 CivicPhase=",1)[1].split("// Apply regional atmosphere",1)[0]
        for token in ("ShouldAdvanceCivicGrowth", "Z<MoonfallWorldCivic::TerritoryCount", "MoonfallWorldCivic::Step", "WorldCivic=MoonfallWorldCivic::Step", "LastCivicGrowthPhase=CivicPhase"):
            self.assertIn(token,civic)
        for forbidden in ("Hero->","bHeroReady","bCampaignReady","SpawnActor","SetTimer"):
            self.assertNotIn(forbidden,civic)
        self.assertLess(mode.index("const int32 CivicPhase="),mode.index("if (!bHeroReady) return;"))
        self.assertIn("AppliedWaystationCivic[6]",header)
        self.assertIn("AppliedWaystationCivic[Zone]==CivicTier",arena)
        self.assertIn("CivicGrowthVisualScale(CivicTier)",arena)
        self.assertIn("for(int32& Tier:AppliedWaystationCivic)Tier=INDEX_NONE;",arena)

    def test_shared_celestial_schedule_and_specialist_routines(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallNpcDecisionPolicy.h").read_text()
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("ResidentCelestialSeconds=Hero->GetCelestialClockSeconds()",mode)
        self.assertIn("Bond,bGuide,bHold,ResidentCelestialSeconds",mode)
        self.assertIn("DailyHour(CelestialSeconds,Now)",movement)
        self.assertIn("Context.hour=DailyHour;",movement)
        self.assertIn("SpecialistDuty(Specialist",movement)
        self.assertIn("HasPresentationCue(Candidate)",movement)
        self.assertIn("bCitizenPresentation||bServicePresentation||bGuard||bScoutPresentation||bSpecialist",movement)
        self.assertIn("LastDailyRoutineAt=Now;",movement)
        self.assertIn("bFreshRoutine",npc)
        self.assertIn('LivingIntent==TEXT("Bathing")',npc)
        self.assertIn("NPC->AllowsAmbientRoutineContact()",mode)
        self.assertIn("Resident->AllowsAmbientRoutineContact()",mode)
        for role in ("Cook","Maid","Guest","Scholar","Tinker","Elder","QuestGiver","Farmer","Miner","Fisher","Healer"):
            self.assertIn("case DutyRole::"+role+":",policy)

    def test_complete_lunar_policy_regressions(self):
        compiler=shutil.which("g++") or shutil.which("clang++")
        if not compiler:self.skipTest("C++17 compiler unavailable")
        tests=SRC.parents[1]/"Tests"
        with tempfile.TemporaryDirectory() as d:
            for name in ("LunarPolicyRegression","LunarRuntimePolicyRegression"):
                with self.subTest(policy=name):
                    source=tests/(name+".cpp")
                    self.assertTrue(source.is_file())
                    exe=Path(d)/name
                    compiled=subprocess.run([compiler,"-std=c++17","-Wall","-Wextra","-Werror",
                        "-pedantic",str(source),"-o",str(exe)],capture_output=True,text=True,timeout=120)
                    self.assertEqual(compiled.returncode,0,compiled.stdout+"\n"+compiled.stderr)
                    result=subprocess.run([str(exe)],capture_output=True,text=True,timeout=30)
                    self.assertEqual(result.returncode,0,result.stdout+"\n"+result.stderr)
                    self.assertIn("PASS",result.stdout)

    def test_civic_atlas_all_territories_and_modal_isolation(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("Civic::AtlasTerritory(Page,Row)",hud)
        self.assertIn("GetRegionalCivicHouseholds(Id)",hud)
        self.assertIn("GetCivicTerritoryHealth(Id)",hud)
        self.assertIn("GetCivicTerritoryConstructionState(Id)",hud)
        self.assertIn("IsCivicTerritoryReliefNeeded(Id)",hud)
        self.assertIn("MoonfallWorldCivic::AtlasToggleHit(MouseX-PanelL,MouseY-PanelT)",hero)
        self.assertIn("||bAtlasChronicleFocus||bCivicAtlasOpen||HasWaterProfessionsPage()",hero)
        self.assertIn("if (bAtlasOpen&&bCivicAtlasOpen) return;",hero)
        self.assertIn("MoonfallWorldCivic::Conditions(Region,Utc/3600)",mode)
        self.assertIn("MoonfallWorldCivic::Linked(From,To)",mode)

    def test_compiled_six_region_rules(self):
        compiler=shutil.which("g++") or shutil.which("clang++")
        if not compiler:self.skipTest("C++17 compiler unavailable")
        code=r'''
#include "MoonfallLivingSimulation.h"
#include "MoonfallWorldCivic.h"
#include "MoonfallNpcDecisionPolicy.h"
#include "MoonfallPackTactics.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallRoadLandmarks.h"
#include <cassert>
#include <initializer_list>
#include <limits>
using namespace MoonfallLivingSimulation;
int main(){
 for(int D=0;D<=100;D+=5)for(int R=0;R<=100;R+=5)
  for(int W=0;W<6;++W)for(int Danger=0;Danger<=100;Danger+=5)for(int Trade=0;Trade<=100;Trade+=25){
   const auto Next=StepCivicGrowth({D,R},static_cast<EWeather>(W),Danger,Trade);
   assert(ValidCivicGrowth(Next));
   if(Danger>=65)assert(Next.Development<=D);
   if(Severe(static_cast<EWeather>(W))||W==static_cast<int>(EWeather::Ash))assert(Next.Development<=D);
  }
 FCivicGrowth Peaceful{},Hostile{};
 for(int I=0;I<60;++I){
  Peaceful=StepCivicGrowth(Peaceful,EWeather::Clear,40,0);
  Hostile=StepCivicGrowth(Hostile,EWeather::Storm,80,100);
 }
 assert(Peaceful.Development==100&&Hostile.Development==0);
 // Completed settlements retain unused construction reserves.
 const auto AtCap=StepCivicGrowth({100,50},EWeather::Clear,40,0);
 assert(AtCap.Development==100&&AtCap.Reserves==54);
 const auto NearCap=StepCivicGrowth({99,70},EWeather::Clear,40,0);
 assert(NearCap.Development==100&&NearCap.Reserves==73);
 const auto FullCap=StepCivicGrowth({100,100},EWeather::Clear,40,0);
 assert(FullCap.Development==100&&FullCap.Reserves==100);
 assert(StepCivicGrowth({20,50},EWeather::Clear,-1,0).Development==20);
 assert(StepCivicGrowth({20,50},static_cast<EWeather>(99),0,0).Reserves==50);
 assert(!ShouldAdvanceCivicGrowth(8,8)&&!ShouldAdvanceCivicGrowth(8,7));
 assert(CivicGrowthVisualScale(3)>CivicGrowthVisualScale(0));
 for(int H=0;H<=CivicHouseholdsMax;++H)for(int D=0;D<=100;++D)for(int R=0;R<=100;++R){
  const int Packed=PackCivicGrowthV2({D,R,H});
  assert(ValidCivicRecordVersion(Packed,2));
  const auto Decoded=UnpackCivicGrowthVersion(Packed,2);
  assert(Decoded.Development==D&&Decoded.Reserves==R&&Decoded.Households==H);
 }
 assert(!ValidCivicRecordVersion(0,3));
 assert(!ValidCivicRecordVersion(CivicRecordStride*(CivicHouseholdsMax+1),2));
 assert(UnpackCivicGrowthVersion(10200,1).Households==4);
 int MigrationDanger[RegionCount]{};
 EWeather MigrationWeather[RegionCount]{};
 for(int A=1;A<=CivicHouseholdsMax;++A)for(int B=0;B<=CivicHouseholdsMax;++B){
  FCivicNetwork Net{};
  Net.Regions[0]={20,15,A};Net.Regions[1]={85,80,B};
  MigrationDanger[0]=65;
  const auto Out=MigrateCivicHouseholds(Net,MigrationDanger,MigrationWeather);
  int BeforeTotal=0,AfterTotal=0;
  for(int Z=0;Z<RegionCount;++Z){
   BeforeTotal+=Net.Regions[Z].Households;AfterTotal+=Out.Regions[Z].Households;
   assert(ValidCivicGrowth(Out.Regions[Z]));
  }
  assert(BeforeTotal==AfterTotal);
  assert(Out.Regions[0].Households==A-((A>1&&B<16)?1:0));
 }
 FCivicNetwork Family{};
 Family.Regions[1]={85,90,4};
 int FamilyStrain[RegionCount]{};
 MigrationDanger[0]=0;
 const auto Formed=StepCivicNetwork(Family,MigrationDanger,MigrationWeather,FamilyStrain);
 assert(Formed.Regions[1].Households==5);
 MigrationWeather[0]=EWeather::Storm;
 Family.Regions[0]={20,10,6};
 assert(MigrateCivicHouseholds(Family,MigrationDanger,MigrationWeather).Regions[0].Households==6);

 // Worldwide graph: campaign, nine northern provinces, and island.
 {
  namespace W=MoonfallWorldCivic;
  assert(W::TerritoryCount==16&&W::NorthIndex(15)==-1&&W::NorthIndex(14)==8);
  assert(W::ValidRecordCount(1,6)&&W::ValidRecordCount(2,6)&&W::ValidRecordCount(3,16));
  assert(!W::ValidRecordCount(3,15)&&!W::ValidRecordCount(3,17)&&!W::ValidRecordCount(4,16));
  assert(W::Decode(PackCivicGrowth({87,65}),1).Households==4);
  assert(W::Decode(PackCivicGrowthV2({87,65,12}),3).Households==12);
  assert(W::Linked(0,15)&&W::Linked(15,6)&&W::Linked(6,7)&&!W::Linked(5,6));
  W::FConditions C{};
  W::FNetwork S{};
  {
   bool Seen[W::TerritoryCount]{};
   for(int Page=0;Page<W::AtlasPages;++Page)
    for(int Row=0;Row<W::AtlasRows;++Row){
     const int Id=W::AtlasTerritory(Page,Row);
     if(Id<0)continue;
     assert(!Seen[Id]);Seen[Id]=true;
     assert(W::Name(Id)[0]!='\0');
    }
   for(int I=0;I<W::TerritoryCount;++I)assert(Seen[I]);
   assert(W::AtlasTerritory(3,3)==15);
   assert(W::AtlasTerritory(-1,0)==-1);
   assert(W::AtlasTerritory(0,4)==-1);
   assert(W::StepAtlasPage(0,-1)==0);
   assert(W::StepAtlasPage(W::AtlasPages-1,1)==W::AtlasPages-1);
   assert(W::AtlasToggleHit(18.f,84.f)&&!W::AtlasToggleHit(18.f,102.f));
  }
  {
   const auto Normal=W::ReceiveRoadCargo({20,10,4},false);
   assert(Normal.Reserves==14&&Normal.Development==20&&Normal.Households==4);
   assert(W::ReceiveRoadCargo({20,10,4},true).Reserves==18);
   assert(W::ReceiveRoadCargo({20,98,4},true).Reserves==100);
   assert(W::ReceiveRoadCargo({20,100,4},false).Reserves==100);
   assert(W::ReceiveRoadCargo({101,10,4},true).Reserves==10);
  }
  {
   const FCivicGrowth Shortage{20,14,4};
   assert(W::CivicReliefNeeded(Shortage,EWeather::Clear,30));
   assert(!W::CivicReliefNeeded({20,15,4},EWeather::Clear,30));
   assert(!W::CivicReliefNeeded({20,0,0},EWeather::Clear,30));
   assert(!W::CivicReliefNeeded(Shortage,EWeather::Storm,30));
   assert(!W::CivicReliefNeeded(Shortage,EWeather::Ash,30));
   assert(!W::CivicReliefNeeded(Shortage,EWeather::Clear,50));
   assert(W::CivicReliefEncounter(EEvent::Dispute,Shortage,EWeather::Clear,30)==EEvent::Merchant);
   assert(W::CivicReliefEncounter(EEvent::Patrol,Shortage,EWeather::Clear,30)==EEvent::Patrol);
   assert(W::CivicReliefEncounter(EEvent::Monster,Shortage,EWeather::Clear,30)==EEvent::Monster);
  }
  {
   assert(W::ConstructionVisualState(85,4)==3);
   assert(W::ConstructionVisualState(85,0)==7);
   assert(W::ConstructionVisualState(85,-1)==-1);
   assert(W::ConstructionPieceVisible(3,2,2));
   assert(W::ConstructionPieceVisible(7,2,0));
   assert(!W::ConstructionPieceVisible(7,2,1));
   assert(!W::ConstructionPieceVisible(7,2,2));
   assert(!W::ConstructionPieceVisible(5,1,0));
   assert(!W::ConstructionPieceVisible(-1,0,0));
   assert(!W::ConstructionPieceVisible(7,3,0));
  }
  {
   using H=W::ECivicHealth;
   assert(W::Health({20,50,0})==H::Vacant);
   assert(W::Health({20,14,4})==H::Crisis);
   assert(W::Health({20,34,4})==H::Strained);
   assert(W::Health({20,50,5})==H::Strained);
   assert(W::Health({20,50,4})==H::Stable);
   assert(W::Health({85,70,16})==H::Flourishing);
   assert(W::Health({101,50,4})==H::Unknown);
   W::FNetwork Ledger{};
   Ledger.Regions[0]={20,0,4};Ledger.Regions[1]={85,80,8};
   Ledger.Regions[15]={20,0,0};
   const auto Totals=W::Summarize(Ledger);
   assert(Totals.Households==4*W::TerritoryCount);
   assert(Totals.Reserves==50*(W::TerritoryCount-3)+80);
   assert(Totals.Occupied==W::TerritoryCount-1&&Totals.Crisis==1&&Totals.Prosperous==1);
  }
  {
   W::FNetwork Corridor{};
   Corridor.Regions[0]={85,90,8};
   Corridor.Regions[2]={20,3,4};
   assert(W::ReliefDistance(Corridor,C,0,2)==2);
   assert(W::ReliefDistance(Corridor,C,0,3)==3);
   assert(W::ReliefDistance(Corridor,C,0,4)==-1);
   assert(W::ReliefDistance(Corridor,C,-1,2)==-1);
   const auto Aid=W::CorridorRelief(Corridor,C);
   assert(Aid.Regions[0].Reserves==87&&Aid.Regions[2].Reserves==6);
   assert(Aid.Regions[1].Reserves==50);
   auto Blocked=C;Blocked.Weather[1]=EWeather::Storm;
   assert(W::CorridorRelief(Corridor,Blocked).Regions[2].Reserves==3);
   Corridor.Regions[1].Households=0;
   assert(W::CorridorRelief(Corridor,C).Regions[2].Reserves==3);
   Corridor.Regions[1].Households=4;Corridor.Regions[0].Households=24;
   Corridor.Regions[0].Reserves=82;
   assert(W::CorridorRelief(Corridor,C).Regions[0].Reserves==81);
  }
  {
   assert(W::ReserveFloor({85,90,8},60)==60);
   assert(W::ReserveFloor({85,90,16},60)==68);
   assert(W::ReserveFloor({85,90,24},45)==61);
   W::FNetwork Pop{};
   Pop.Regions[15]={85,70,16};Pop.Regions[0]={20,20,4};
   assert(W::Trade(Pop,C).Regions[15].Reserves==68);
   Pop.Regions[15]={85,55,16};Pop.Regions[0].Reserves=10;
   assert(W::Relief(Pop,C).Regions[15].Reserves==53);
   Pop.Regions[15]={85,73,16};Pop.Regions[0]={20,0,0};
   assert(W::PrepareResettlement(Pop,C).Regions[15].Reserves==68);
   Pop.Regions[15].Reserves=67;Pop.Regions[0].Reserves=40;
   assert(W::Resettle(Pop,C).Regions[0].Households==0);
  }
  {
   W::FNetwork Cache{};
   Cache.Regions[15]={10,0,0};
   Cache.Regions[0]={85,90,8};
   const auto Prepared=W::PrepareResettlement(Cache,C);
   assert(Prepared.Regions[15].Reserves==8&&Prepared.Regions[0].Reserves==82);
   assert(Prepared.Regions[15].Households==0);
   auto Closed=C;Closed.Weather[15]=EWeather::Storm;
   assert(W::PrepareResettlement(Cache,Closed).Regions[15].Reserves==0);
   Cache.Regions[0].Reserves=65;
   assert(W::PrepareResettlement(Cache,C).Regions[0].Reserves==60);
   Cache.Regions[0].Reserves=90;Cache.Regions[15].Reserves=39;
   const auto Ready=W::PrepareResettlement(Cache,C);
   assert(Ready.Regions[15].Reserves==40&&Ready.Regions[0].Reserves==89);
   assert(W::Resettle(Ready,C).Regions[15].Households==1);
  }
  {
   W::FNetwork VacantDonor{};
   VacantDonor.Regions[15]={50,90,0};
   VacantDonor.Regions[0]={20,10,4};
   assert(W::Trade(VacantDonor,C).Regions[15].Reserves==90);
   assert(W::Relief(VacantDonor,C).Regions[15].Reserves==90);
   VacantDonor.Regions[15].Households=1;
   assert(W::Trade(VacantDonor,C).Regions[15].Reserves<90);
   VacantDonor.Regions[15]={20,10,0};
   VacantDonor.Regions[0]={50,90,4};
   assert(W::Trade(VacantDonor,C).Regions[15].Reserves>10);
   assert(W::Relief(VacantDonor,C).Regions[15].Reserves>10);
  }
  {
   const auto Quiet=W::VacancyDecay({50,40,0},EWeather::Clear,20);
   assert(Quiet.Development==49&&Quiet.Reserves==39&&Quiet.Households==0);
   const auto Storm=W::VacancyDecay({50,40,0},EWeather::Storm,20);
   assert(Storm.Development==48&&Storm.Reserves==38);
   assert(W::VacancyDecay({50,40,0},EWeather::Clear,65).Development==48);
   const auto Empty=W::VacancyDecay({0,0,0},EWeather::Ash,80);
   assert(Empty.Development==0&&Empty.Reserves==0);
   assert(W::VacancyDecay({50,40,1},EWeather::Clear,20).Development==50);
   W::FNetwork VacantWorld{};
   for(int I=0;I<W::TerritoryCount;++I)VacantWorld.Regions[I]={50,40,0};
   const auto Next=W::Step(VacantWorld,C);
   for(int I=0;I<W::TerritoryCount;++I)
    assert(Next.Regions[I].Development==49&&Next.Regions[I].Reserves==39&&Next.Regions[I].Households==0);
  }
  {
   W::FNetwork Evac{};
   Evac.Regions[15]={20,0,1};
   Evac.Regions[0]={85,80,8};
   const auto Moved=W::Migrate(Evac,C);
   assert(Moved.Regions[15].Households==0&&Moved.Regions[0].Households==9);
   Evac.Regions[15].Reserves=1;
   assert(W::Migrate(Evac,C).Regions[15].Households==1);
   auto Crisis=C;Crisis.Danger[15]=85;
   assert(W::Migrate(Evac,Crisis).Regions[15].Households==0);
   Crisis.Weather[15]=EWeather::Storm;
   assert(W::Migrate(Evac,Crisis).Regions[15].Households==1);
   Crisis=C;Crisis.Danger[15]=85;Crisis.Danger[0]=80;Crisis.Danger[6]=80;
   assert(W::Migrate(Evac,Crisis).Regions[15].Households==1);
  }
  {
   W::FNetwork Vacant{};
   Vacant.Regions[15]={20,40,0};
   Vacant.Regions[0]={50,60,5};
   const auto Settled=W::Resettle(Vacant,C);
   assert(Settled.Regions[15].Households==1&&Settled.Regions[15].Reserves==35);
   assert(Settled.Regions[0].Households==4);
   int BeforeTotal=0,AfterTotal=0;
   for(int I=0;I<W::TerritoryCount;++I){
    BeforeTotal+=Vacant.Regions[I].Households;AfterTotal+=Settled.Regions[I].Households;
   }
   assert(BeforeTotal==AfterTotal);
   auto Unsafe=C;Unsafe.Danger[15]=35;
   assert(W::Resettle(Vacant,Unsafe).Regions[15].Households==0);
   Unsafe=C;Unsafe.Weather[15]=EWeather::Ash;
   assert(W::Resettle(Vacant,Unsafe).Regions[15].Households==0);
   Vacant.Regions[0].Households=4;
   assert(W::Resettle(Vacant,C).Regions[15].Households==0);
   Vacant.Regions[15].Reserves=100;
   assert(W::Step(Vacant,C).Regions[15].Households==0);
  }
  {
   const auto Rebuilt=W::Reconstruct({20,45,4},EWeather::Clear,20,20);
   assert(Rebuilt.Development==22&&Rebuilt.Reserves==43&&Rebuilt.Households==4);
   const auto Near=W::Reconstruct({34,45,4},EWeather::Clear,20,20);
   assert(Near.Development==35&&Near.Reserves==44);
   assert(W::Reconstruct({20,44,4},EWeather::Clear,20,20).Development==20);
   assert(W::Reconstruct({20,45,1},EWeather::Clear,20,20).Development==20);
   assert(W::Reconstruct({20,45,4},EWeather::Storm,20,20).Development==20);
   assert(W::Reconstruct({20,45,4},EWeather::Clear,35,20).Development==20);
   assert(W::Reconstruct({20,45,4},EWeather::Clear,20,50).Development==20);
   assert(W::Reconstruct({35,100,4},EWeather::Clear,20,20).Reserves==100);
  }
  assert(W::HouseholdEconomy({50,50,12},EWeather::Clear,30,20).Reserves==51);
  assert(W::HouseholdEconomy({50,50,12},EWeather::Storm,30,20).Reserves==47);
  assert(W::HouseholdEconomy({50,50,12},EWeather::Clear,50,20).Reserves==47);
  assert(W::HouseholdEconomy({50,50,12},EWeather::Clear,30,65).Reserves==47);
  assert(W::HouseholdEconomy({50,1,12},EWeather::Ash,30,20).Reserves==0);
  assert(W::HouseholdEconomy({50,100,12},EWeather::Clear,30,20).Reserves==100);
  assert(W::HouseholdEconomy({50,50,0},EWeather::Clear,30,20).Reserves==50);
  assert(W::HouseholdEconomy({50,50,12},EWeather::Clear,-1,20).Reserves==50);
  {
   W::FNetwork Aid{};
   Aid.Regions[15].Reserves=50;
   Aid.Regions[0].Reserves=10;
   Aid.Regions[6].Reserves=5;
   const auto Help=W::Relief(Aid,C);
   // Other default-stock neighbors can also contribute, but total supplies remain unchanged.
   assert(Help.Regions[15].Reserves==46);
   assert(Help.Regions[6].Reserves>=9);
   int BeforeTotal=0,AfterTotal=0;
   for(int I=0;I<W::TerritoryCount;++I){
    BeforeTotal+=Aid.Regions[I].Reserves;AfterTotal+=Help.Regions[I].Reserves;
    assert(ValidCivicGrowth(Help.Regions[I]));
   }
   assert(BeforeTotal==AfterTotal);
   auto Closed=C;Closed.Strain[15]=80;
   assert(W::Relief(Aid,Closed).Regions[15].Reserves==50);
   Closed=C;Closed.Weather[15]=EWeather::Storm;
   assert(W::Relief(Aid,Closed).Regions[15].Reserves==50);
   Aid.Regions[15].Reserves=49;
   assert(W::Relief(Aid,C).Regions[15].Reserves==49);
  }
  S.Regions[15]={85,85,8};S.Regions[6]={20,20,4};
  const auto Trade=W::Trade(S,C);
  assert(Trade.Regions[15].Reserves==80&&Trade.Regions[6].Reserves==25);
  C.Strain[15]=80;
  assert(W::Trade(S,C).Regions[15].Reserves==85);
  C.Strain[15]=79;
  assert(W::Trade(S,C).Regions[15].Reserves==80);
  C.Strain[15]=0;
  C.Weather[15]=EWeather::Storm;
  assert(W::Trade(S,C).Regions[15].Reserves==85);
  C.Weather[15]=EWeather::Clear;
  S.Regions[6]={20,10,6};S.Regions[15]={85,85,8};C.Danger[6]=65;
  const auto Migrated=W::Migrate(S,C);
  assert(Migrated.Regions[6].Households==5&&Migrated.Regions[15].Households==9);
  C.Weather[6]=EWeather::Ash;
  assert(W::Migrate(S,C).Regions[6].Households==6);
  C.Weather[6]=EWeather::Clear;
  C.Strain[15]=80;
  assert(W::Migrate(S,C).Regions[15].Households==8);
  C.Strain[15]=0;
  int TotalBefore=0,TotalAfter=0;
  for(int I=0;I<W::TerritoryCount;++I){TotalBefore+=S.Regions[I].Households;TotalAfter+=Migrated.Regions[I].Households;}
  assert(TotalBefore==TotalAfter);
  const auto Month=W::CatchUp(S,3600,2595600),Capped=W::CatchUp(S,3600,9999999);
  for(int I=0;I<W::TerritoryCount;++I){
   assert(ValidCivicGrowth(Month.Regions[I]));
   assert(PackCivicGrowthV2(Month.Regions[I])==PackCivicGrowthV2(Capped.Regions[I]));
  }
  auto Invalid=S;Invalid.Regions[15].Households=25;
  assert(W::CatchUp(Invalid,3600,2595600).Regions[15].Households==25);
 }
 assert(StepCivicGrowth({100,70},EWeather::Clear,40,0).Reserves==74);
 for(int Z=0;Z<RegionCount;++Z)for(int L=0;L<CivicConstructionLots;++L)
  for(int P=0;P<CivicPiecesPerLot;++P)assert(CivicPieceIndex(Z,L,P)==Z*9+L*3+P);
 int CivicDanger[RegionCount]{};
 EWeather CivicWeather[RegionCount]{};
 int CivicStrain[RegionCount]{};
 for(int A=0;A<=100;++A)for(int B=0;B<=100;++B){
  FCivicNetwork Net{};
  Net.Regions[1].Reserves=A;Net.Regions[2].Reserves=B;
  const auto Out=ExchangeCivicReserves(Net,CivicDanger,CivicWeather);
  int BeforeTotal=0,AfterTotal=0;
  for(int Z=0;Z<RegionCount;++Z){
   BeforeTotal+=Net.Regions[Z].Reserves;AfterTotal+=Out.Regions[Z].Reserves;
   assert(ValidCivicGrowth(Out.Regions[Z]));
   assert(Net.Regions[Z].Development==Out.Regions[Z].Development);
  }
  assert(BeforeTotal==AfterTotal);
 }
 FCivicNetwork Surplus{};
 Surplus.Regions[1].Reserves=65;Surplus.Regions[0].Reserves=20;Surplus.Regions[2].Reserves=20;
 const auto Distributed=ExchangeCivicReserves(Surplus,CivicDanger,CivicWeather);
 assert(Distributed.Regions[1].Reserves==60&&Distributed.Regions[0].Reserves==25&&Distributed.Regions[2].Reserves==20);
 CivicDanger[1]=65;
 assert(ExchangeCivicReserves(Surplus,CivicDanger,CivicWeather).Regions[1].Reserves==65);
 CivicDanger[1]=0;CivicWeather[1]=EWeather::Storm;
 assert(ExchangeCivicReserves(Surplus,CivicDanger,CivicWeather).Regions[1].Reserves==65);
 CivicWeather[1]=EWeather::Clear;
 assert(ValidCivicGrowth(StepCivicNetwork(Surplus,CivicDanger,CivicWeather,CivicStrain).Regions[1]));
 const auto OfflineNet=CatchUpCivicGrowthNetwork(Surplus,3600,2595600);
 const auto CappedNet=CatchUpCivicGrowthNetwork(Surplus,3600,9999999);
 for(int Z=0;Z<RegionCount;++Z){
  assert(ValidCivicGrowth(OfflineNet.Regions[Z]));
  assert(OfflineNet.Regions[Z].Development==CappedNet.Regions[Z].Development);
  assert(OfflineNet.Regions[Z].Reserves==CappedNet.Regions[Z].Reserves);
 }
 for(int D=0;D<=100;++D)for(int R=0;R<=100;++R){
  const int Packed=PackCivicGrowth({D,R});
  assert(ValidCivicRecord(Packed));
  const auto Decoded=UnpackCivicGrowth(Packed);
  assert(Decoded.Development==D&&Decoded.Reserves==R);
 }
 assert(!ValidCivicRecord(-1)&&!ValidCivicRecord(10201));
 assert(!ValidCivicUtc(0)&&!ValidCivicUtc(CivicMaxUtc+1));
 assert(CivicSaveTimestamp(7200,3600)==7200&&CivicSaveTimestamp(7200,10800)==10800);
 assert(CivicSaveTimestamp(0,0)==0&&CivicSaveTimestamp(-1,3600)==0);
 assert(OfflineCivicSteps(3600,2595599)==719&&OfflineCivicSteps(3600,2595600)==720);
 for(int Z=0;Z<RegionCount;++Z)for(int H=0;H<720;++H){
  const auto C=OfflineCivicConditions(Z,H);
  assert(ValidWeather(C.Weather)&&C.Danger>=0&&C.Danger<=100&&C.Strain>=0&&C.Strain<=100);
 }
 FCivicNetwork Corrupt=Surplus;
 Corrupt.Regions[2].Reserves=-1;
 const auto Rejected=CatchUpCivicGrowthNetwork(Corrupt,3600,2595600);
 for(int Z=0;Z<RegionCount;++Z){
  assert(Rejected.Regions[Z].Development==Corrupt.Regions[Z].Development);
  assert(Rejected.Regions[Z].Reserves==Corrupt.Regions[Z].Reserves);
 }
 assert(OfflineCivicSteps(3600,7199)==0&&OfflineCivicSteps(3600,7200)==1);
 assert(OfflineCivicSteps(7200,3600)==0&&OfflineCivicSteps(3600,360000)==99&&OfflineCivicSteps(3600,9999999)==OfflineCivicHourCap);
 for(int Z=0;Z<RegionCount;++Z){
  const auto A=CatchUpCivicGrowth({20,50},Z,3600,2595600);
  const auto B=CatchUpCivicGrowth({20,50},Z,3600,9999999);
  assert(ValidCivicGrowth(A)&&A.Development==B.Development&&A.Reserves==B.Reserves);
  const auto Unchanged=CatchUpCivicGrowth({20,50},Z,7200,3600);
  assert(Unchanged.Development==20&&Unchanged.Reserves==50);
 }
 for(int Minute=0;Minute<1440;++Minute)for(unsigned Flags=0;Flags<16;++Flags){
  const float Hour=Minute/60.f;
  const bool Expected=Flags==7&&((Minute>=360&&Minute<390)||(Minute>=1200&&Minute<1230));
  assert(MoonfallNpcPolicy::PrivateBathWindow(Hour,(Flags&1)!=0,(Flags&2)!=0,(Flags&4)!=0,(Flags&8)!=0)==Expected);
 }
 assert(!MoonfallNpcPolicy::PrivateBathWindow(std::numeric_limits<float>::quiet_NaN(),true,true,true,false));
 assert(!MoonfallNpcPolicy::PrivateBathWindow(std::numeric_limits<float>::infinity(),true,true,true,false));
 for(int hp=1;hp<=100;++hp){
  for(int damage=1;damage<=125;++damage){
   assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(float(hp),float(damage),true)==hp);
   assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(float(hp),float(damage),false)==(damage>=hp?0.f:float(hp-damage)));
  }
 }
 assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(0.f,25.f,false)==0.f);
 assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(50.f,-1.f,false)==50.f);
 assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(50.f,std::numeric_limits<float>::infinity(),false)==50.f);
 assert(MoonfallWorldPolicy::ResidentHealthAfterStrike(50.f,std::numeric_limits<float>::quiet_NaN(),false)==50.f);
 // All 32 combinations of the five essential-service/quest flags.
 for(unsigned flags=0;flags<32;++flags){
  const bool protectedRole=MoonfallWorldPolicy::ProtectedResident(
   (flags&1u)!=0,(flags&2u)!=0,(flags&4u)!=0,(flags&8u)!=0,(flags&16u)!=0);
  assert(protectedRole==(flags!=0));
  for(int score=-1000;score<=1000;score+=100){
   const int expected=protectedRole?score:MoonfallWorldPolicy::ClampAlignment(score-25);
   assert(MoonfallWorldPolicy::AlignmentAfterResidentKill(score,true,protectedRole,false,25)==expected);
  }
 }
 assert(!ValidCelestialWait(0)&&!ValidCelestialWait(25));
 for(int Hours=1;Hours<=24;++Hours){
  assert(ValidCelestialWait(Hours));
  assert(WaitCelestialClock(7100.0,Hours)==std::fmod(7100.0+Hours*300.0,CelestialDaySeconds));
 }
 assert(WaitCelestialClock(123.0,24)==123.0);
 assert(WaitCelestialClock(123.0,0)==123.0);
 assert(WaitCelestialClock(-1.0,1)==-1.0);
 assert(ValidCelestialSave(-1.0)&&ValidCelestialSave(0.0)&&ValidCelestialSave(7199.9));
 assert(!ValidCelestialSave(-2.0)&&!ValidCelestialSave(7200.0));
 assert(!ValidCelestialSave(std::numeric_limits<double>::quiet_NaN()));
 assert(!ValidCelestialSave(std::numeric_limits<double>::infinity()));
 assert(AdvanceCelestialClock(7199.0,10.0,12.0)==1.0);
 assert(AdvanceCelestialClock(-1.0,10.0,15.0)==5.0);
 assert(AdvanceCelestialClock(125.0,10.0,9.0)==125.0);
 assert(AdvanceCelestialClock(125.0,10.0,std::numeric_limits<double>::infinity())==125.0);
 assert(CelestialLightBucket(0)==0&&CelestialLightBucket(1439)==143);
 assert(GlobalCelestialLightScale(72)==1.f&&GlobalCelestialLightScale(0)>=0.29f);
 for(int Bucket=0;Bucket<144;++Bucket){
  const float Scale=GlobalCelestialLightScale(Bucket);
  assert(Scale>=0.29f&&Scale<=1.f);
  if(Bucket<72)assert(Scale<=GlobalCelestialLightScale(Bucket+1));
  if(Bucket>72)assert(Scale<=GlobalCelestialLightScale(Bucket-1));
 }
 assert(CelestialMinute(0.0)==720&&CelestialMinute(3600.0)==0);
 assert(CelestialMinute(7200.0)==720&&CelestialMinute(7205.0)==721);
 assert(CelestialMinute(-1.0)==720);
 assert(CelestialMinute(std::numeric_limits<double>::infinity())==720);
 assert(CelestialMinute(std::numeric_limits<double>::quiet_NaN())==720);
 for(int Minute=0;Minute<1440;++Minute){
  assert(CelestialHour(Minute)==Minute/60);
  const float Scale=RegionalCelestialLightScale(CelestialHour(Minute));
  assert(Scale>=0.69f&&Scale<=1.f);
 }
 assert(RegionalCelestialLightScale(12)==1.f);
 assert(RegionalCelestialLightScale(0)<RegionalCelestialLightScale(6));
 assert(RegionalCelestialLightScale(-1)==1.f&&RegionalCelestialLightScale(24)==1.f);
 assert(MoonfallPackTactics::RoleForBossMinion(0)==MoonfallPackTactics::CombatRole::Vanguard);
 assert(MoonfallPackTactics::IsCasterRole(MoonfallPackTactics::RoleForBossMinion(1)));
 assert(MoonfallPackTactics::RoleForEncounterSlot(1,false)==MoonfallPackTactics::CombatRole::Ranged);
 assert(MoonfallPackTactics::RoleForEncounterSlot(1,true)==MoonfallPackTactics::CombatRole::PackLeader);
 assert(MoonfallPackTactics::RangedRepositionMode(279)==-1);
 assert(MoonfallPackTactics::RangedRepositionMode(390)==0);
 assert(MoonfallPackTactics::RangedRepositionMode(521)==1);
 assert(MoonfallPackTactics::RangedProjectileWindup(true)>MoonfallPackTactics::RangedProjectileWindup(false));
 for(unsigned int id=0;id<32;++id){
  assert(MoonfallPackTactics::ApproachLaneIndex(id)==id%8u);
  assert(MoonfallPackTactics::ApproachLaneDistance(id)>=70.f&&MoonfallPackTactics::ApproachLaneDistance(id)<=145.f);
  assert(MoonfallPackTactics::AttackSlotDelay(99,id)==MoonfallPackTactics::AttackSlotDelay(2,id));
 }
 assert(!MoonfallPackTactics::ShouldYieldAttackSlot(0));
 assert(MoonfallPackTactics::ShouldYieldAttackSlot(1));
 assert(MoonfallPackTactics::YieldRepositionStep(140,145,0.1f,true)==18.f);
 assert(MoonfallPackTactics::YieldRepositionStep(50,145,0.1f,true)==0.f);
 assert(MoonfallPackTactics::YieldRepositionStep(140,145,0.1f,false)==0.f);
 assert(MoonfallPackTactics::YieldRepositionStep(std::numeric_limits<double>::infinity(),145,0.1f,true)==0.f);
 assert(MoonfallWorldPolicy::FreshCompanionThreat(12,10,1,350.0*350.0));
 assert(!MoonfallWorldPolicy::FreshCompanionThreat(12.01,10,1,0));
 assert(!MoonfallWorldPolicy::FreshCompanionThreat(9,10,1,0));
 assert(!MoonfallWorldPolicy::FreshCompanionThreat(12,10,0,0));
 assert(!MoonfallWorldPolicy::FreshCompanionThreat(12,10,1,350.0*350.0+1));
 assert(!MoonfallWorldPolicy::FreshCompanionThreat(12,10,std::numeric_limits<float>::quiet_NaN(),0));
 for(int hp=0;hp<=100;++hp)assert(MoonfallWorldPolicy::CanCompanionSupportOffensively(float(hp))==(hp>25));
 assert(MoonfallWorldPolicy::FollowerStepBudget(200,0,0.2)==24);
 assert(MoonfallWorldPolicy::FollowerStepBudget(200,24,0.2)==48);
 assert(MoonfallWorldPolicy::FollowerStepBudget(200,60,0.5)==24);
 assert(MoonfallWorldPolicy::FollowerStepBudget(40,60,0.2)==20);
 assert(MoonfallWorldPolicy::FollowerStepBudget(200,0,0.2,101)==0);
 assert(MoonfallWorldPolicy::RoadTravelStepBudget(200,75)==75);
 assert(MoonfallWorldPolicy::RoadTravelStepBudget(20,75)==20);
 assert(MoonfallWorldPolicy::RoadTravelStepBudget(0,75)==0);
 assert(MoonfallWorldPolicy::RoadTravelStepBudget(100,101)==0);
 assert(MoonfallWorldPolicy::RoadTravelStepBudget(std::numeric_limits<double>::quiet_NaN(),75)==0);
 // The unobstructed route must finish within the escort estimate.
 for(int Distance=221;Distance<=2000;++Distance){
  double Remaining=Distance-40.0;
  int Pulses=0;
  while(Remaining>0){Remaining-=MoonfallWorldPolicy::RoadTravelStepBudget(Remaining,75);++Pulses;}
  assert(Pulses==int(std::ceil((Distance-40.0)/75.0)));
 }
 assert(MoonfallWorldPolicy::CompanionTravelFormation(10000,0,true,false));
 assert(!MoonfallWorldPolicy::CompanionTravelFormation(10000,0,false,false));
 assert(!MoonfallWorldPolicy::CompanionTravelFormation(250000,0,true,true));
 assert(MoonfallWorldPolicy::CompanionTravelStepCap(550,900*900)==100);
 for(int score=-1000;score<=1000;++score){
  const int stage=MoonfallWorldPolicy::AlignmentAdornmentStage(score);
  const int expectedStage=score<=-900?-2:score<=-750?-1:score>=900?2:score>=750?1:0;
  assert(stage==expectedStage);
  const float cue=MoonfallWorldPolicy::SeraphFinisherEnvelope((score+1000)/2000.f,false);
  assert(cue>=0.f&&cue<=1.00001f);
  assert(MoonfallWorldPolicy::SeraphFinisherEnvelope((score+1000)/2000.f,true)==0.f);
  assert(stage==-MoonfallWorldPolicy::AlignmentAdornmentStage(-score));
  using Memory=MoonfallWorldPolicy::ResidentMemory;
  using Mood=MoonfallWorldPolicy::Mood;
  using Choice=MoonfallWorldPolicy::MoralityChoice;
  const auto threat=MoonfallWorldPolicy::ResolveResidentMemory(static_cast<int>(Choice::Cruelty),true);
  assert(threat==Memory::ThreatenedButHelped);
  assert(MoonfallWorldPolicy::ApplyMoralityMood(MoonfallWorldPolicy::ApplyResidentMemoryMood(Mood::Calm,threat),score,false)==Mood::Wary);
  const auto help=MoonfallWorldPolicy::ResolveResidentMemory(static_cast<int>(Choice::Generosity),false);
  assert(help==Memory::Supplies);
  assert(MoonfallWorldPolicy::ApplyMoralityMood(MoonfallWorldPolicy::ApplyResidentMemoryMood(Mood::Calm,help),score,false)==Mood::Warm);
  assert(MoonfallWorldPolicy::ApplyResidentMemoryMood(Mood::Vigilant,help)==Mood::Vigilant);
  using Welfare=MoonfallWorldPolicy::SettlementWelfare;
  const auto local=MoonfallWorldPolicy::SettlementDeedWeight(static_cast<int>(Choice::ProtectSettlement),true);
  assert(local==4&&MoonfallWorldPolicy::WelfareForDeeds(local)==Welfare::Recovering);
  assert(MoonfallWorldPolicy::WelfareForDeeds(local+local)==Welfare::Thriving);
  assert(MoonfallWorldPolicy::WelfareForDeeds(-6)==Welfare::Distressed);
  assert(MoonfallWorldPolicy::WelfareForDeeds(-3)==Welfare::Strained);
  assert(MoonfallWorldPolicy::WelfareForDeeds(0)==Welfare::Stable);
  assert(MoonfallWorldPolicy::WelfarePillarScale(Welfare::Stable)==1.f);
  assert(MoonfallWorldPolicy::WelfarePillarScale(Welfare::Distressed)<MoonfallWorldPolicy::WelfarePillarScale(Welfare::Strained));
  assert(MoonfallWorldPolicy::WelfarePillarScale(Welfare::Recovering)<MoonfallWorldPolicy::WelfarePillarScale(Welfare::Thriving));
  for(int outcome=-1;outcome<=10;++outcome){
   const int weight=MoonfallWorldPolicy::SettlementDeedWeight(outcome,false);
   assert(weight>=-3&&weight<=3);
   assert(MoonfallWorldPolicy::SettlementDeedWeight(outcome,true)==weight+1);
  }
  const auto unchanged=MoonfallWorldPolicy::PreviewAlignmentTransition(score,score);
  assert(!unchanged.RankChanged&&!unchanged.WingsGained&&!unchanged.WingsLost&&!unchanged.CrownGained&&!unchanged.CrownLost);
  if(score<1000){
   const auto forward=MoonfallWorldPolicy::PreviewAlignmentTransition(score,score+1);
   const auto back=MoonfallWorldPolicy::PreviewAlignmentTransition(score+1,score);
   assert(forward.WingsGained==back.WingsLost&&forward.WingsLost==back.WingsGained);
   assert(forward.CrownGained==back.CrownLost&&forward.CrownLost==back.CrownGained);
   assert(forward.RankChanged==back.RankChanged);
  }
  const auto seraph=MoonfallWorldPolicy::SeraphVisuals(score,false,false,false);
  const auto active=MoonfallWorldPolicy::SeraphVisuals(score,true,true,false);
  const auto reduced=MoonfallWorldPolicy::SeraphVisuals(score,true,true,true);
  assert(seraph.WingSpread>=0.f&&seraph.WingSpread<=1.31f);
  assert(active.WingSpread>=seraph.WingSpread&&active.WingSpread<=1.51f);
  assert(reduced.WingSpread==seraph.WingSpread&&reduced.CrownIntensity==seraph.CrownIntensity);
  assert(active.CrownIntensity>=seraph.CrownIntensity&&active.CrownIntensity<=750.f);
  assert((seraph.WingSpread>0.f)==(score>=750));
  assert((seraph.CrownIntensity>0.f)==(score>=900));
  assert(seraph.Radiance>=0.f&&seraph.Radiance<=1.f);
  const int next=MoonfallWorldPolicy::NextAlignmentMilestone(score);
  assert(next>=-1000&&next<=1000);
  assert(score<0?next<=score:next>=score);
  if(score>750){
   const auto previous=MoonfallWorldPolicy::SeraphVisuals(score-1,false,false,false);
   assert(seraph.WingSpread>=previous.WingSpread&&seraph.CrownIntensity>=previous.CrownIntensity);
  }
  const auto v=MoonfallWorldPolicy::AlignmentVisuals(score);
  const auto mirror=MoonfallWorldPolicy::AlignmentVisuals(-score);
  assert(v.Radiance==mirror.Corruption&&v.Angelic==mirror.Demonic);
  assert(v.Radiance>=0.f&&v.Radiance<=1.f&&v.Corruption>=0.f&&v.Corruption<=1.f);
  assert(v.Radiance==0.f||v.Corruption==0.f);
  const int magnitude=score<0?-score:score;
  const float strength=MoonfallWorldPolicy::AlignmentOverlayStrength(score);
  assert(strength>=0.f&&strength<=1.f);
  assert((strength==0.f)==(magnitude<100));
  assert(v.Radiance==(score>0?strength:0.f));
  assert(v.Corruption==(score<0?strength:0.f));
  assert((v.Angelic>0.f)==(score>=750));
  assert((v.Demonic>0.f)==(score<=-750));
  if(magnitude<1000)
   assert(MoonfallWorldPolicy::AlignmentOverlayStrength(magnitude+1)>=strength);
  if(magnitude>0)
   assert(MoonfallWorldPolicy::AlignmentOverlayStrength(magnitude-1)<=strength);

  assert(MoonfallWorldPolicy::AlignmentAfterDeed(score,0,true)==score);
  assert(MoonfallWorldPolicy::AlignmentAfterResidentKill(score,true,true,false,25)==score);
 }
 using MR=MoonfallWorldPolicy::MoralityRank;
 for(int score=-1000;score<=1000;++score){
  const MR expected=score<=-900?MR::Abyssal:score<=-750?MR::Demonic:score<=-500?MR::Fallen:
      score<=-250?MR::Corrupted:score<=-100?MR::Awakening:
      score<100?MR::Neutral:score<250?MR::Awakening:
      score<500?MR::Virtuous:score<750?MR::Ascendant:score<900?MR::Divine:MR::Celestial;
  assert(MoonfallWorldPolicy::RankForAlignment(score)==expected);
 }
 // Every rank is reachable and extreme titles reverse when alignment recedes.
 bool reached[10]={};
 for(int score=-1000;score<=1000;++score){
  const int rank=static_cast<int>(MoonfallWorldPolicy::RankForAlignment(score));
  assert(rank>=0&&rank<10);
  reached[rank]=true;
 }
 for(bool present:reached)assert(present);
 assert(MoonfallWorldPolicy::RankForAlignment(MoonfallWorldPolicy::AlignmentAfterDeed(900,-1,true))==MR::Divine);
 assert(MoonfallWorldPolicy::RankForAlignment(MoonfallWorldPolicy::AlignmentAfterDeed(-900,1,true))==MR::Demonic);
 assert(MoonfallWorldPolicy::RankForAlignment(std::numeric_limits<int>::min())==MR::Abyssal);
 assert(MoonfallWorldPolicy::RankForAlignment(std::numeric_limits<int>::max())==MR::Celestial);
 // Exhaustively cover every valid alignment with boundary and extreme deltas.
 for(int score=-1000;score<=1000;++score){
  for(int delta : {std::numeric_limits<int>::min(),-2001,-2000,-1500,-1001,-1000,-25,-1,0,1,25,1000,1001,1500,2000,2001,std::numeric_limits<int>::max()}){
   const long long sum=static_cast<long long>(score)+delta;
   const int expected=sum<-1000?-1000:sum>1000?1000:static_cast<int>(sum);
   assert(MoonfallWorldPolicy::AlignmentAfterDeed(score,delta,true)==expected);
   assert(MoonfallWorldPolicy::AlignmentAfterDeed(score,delta,false)==score);
  }
 }
 using MC=MoonfallWorldPolicy::MoralityChoice;
 for(int score=-1000;score<=1000;++score){
  const int gift=MoonfallWorldPolicy::AlignmentAfterChoice(score,MC::Generosity,true,false)-score;
  const int threat=MoonfallWorldPolicy::AlignmentAfterChoice(score,MC::Cruelty,true,false)-score;
  assert(gift==(score>990?1000-score:10));
  assert(threat==(score<-975?-1000-score:-25));
 }
 // Every dialogue row shares the same bounded preview and outcome policy.
 const int costs[]={5,0,0,15,30},weights[]={10,0,-25,20,35},bonds[]={3,0,-10,6,10},reps[]={1,0,-3,3,6};
 for(int row=0;row<MoonfallWorldPolicy::ResidentMoralDecisionCount;++row){
  const auto d=MoonfallWorldPolicy::ResidentMoralDecisionFor(row);
  assert(d.Cost==costs[row]&&d.BondDelta==bonds[row]&&d.FactionDelta==reps[row]);
  for(int score=-1000;score<=1000;++score){
   assert(MoonfallWorldPolicy::AlignmentAfterChoice(score,d.Outcome,true,false)==MoonfallWorldPolicy::ClampAlignment(score+weights[row]));
   assert(MoonfallWorldPolicy::AlignmentAfterChoice(score,d.Outcome,false,false)==score);
   assert(MoonfallWorldPolicy::AlignmentAfterChoice(score,d.Outcome,true,true)==score);
  }
  for(int bond=-100;bond<=100;++bond){
   const int sum=bond+bonds[row];
   assert(MoonfallWorldPolicy::ResidentMoralBondAfter(bond,row)==(sum<-100?-100:sum>100?100:sum));
   const int repSum=bond+reps[row];
   assert(MoonfallWorldPolicy::ResidentMoralFactionAfter(bond,row)==(repSum<-100?-100:repSum>100?100:repSum));
  }
 }
 assert(MoonfallWorldPolicy::AlignmentAfterDeed(0,std::numeric_limits<int>::max(),true)==1000);
 assert(MoonfallWorldPolicy::AlignmentAfterDeed(0,std::numeric_limits<int>::min(),true)==-1000);
 assert(MoonfallWorldPolicy::NewsPriority(56,true,30)>MoonfallWorldPolicy::NewsPriority(75,false,180));
 assert(MoonfallWorldPolicy::NewsPriority(55,true,180)==55);
 assert(MoonfallWorldPolicy::NewsPriority(75,true,29.9)==75);
 assert(MoonfallWorldPolicy::NewsPriority(75,true,0)==0);
 assert(MoonfallWorldPolicy::NewsPriority(75,true,std::numeric_limits<double>::infinity())==0);
 assert(MoonfallWorldPolicy::NewsPriority(75,true,std::numeric_limits<double>::quiet_NaN())==0);
 assert(MoonfallWorldPolicy::NewsPriority(101,true,180)==0);
 for(int danger=0;danger<=100;++danger){
  assert(RegionalAllowsSocial(danger)==(danger<65));
  assert((RegionalRoutine(ERole::Guard,danger,true)==ERegionalRoutine::GuardWatch)==(danger>=35));
  assert((RegionalRoutine(ERole::Citizen,danger,true)==ERegionalRoutine::ReturnHome)==(danger>=65));
  assert(RegionalRoutine(ERole::Merchant,danger,false)==ERegionalRoutine::Normal);
  assert(RegionalRoutine(ERole::Merchant,danger,true)==(danger>=35?ERegionalRoutine::CautiousWork:ERegionalRoutine::Normal));
  assert(RegionalRoutine(ERole::Scout,danger,true)==(danger>=35?ERegionalRoutine::CautiousWork:ERegionalRoutine::Normal));
  assert(RegionalRoutine(ERole::Citizen,danger,true)==(danger>=65?ERegionalRoutine::ReturnHome:danger>=35?ERegionalRoutine::CautiousWork:ERegionalRoutine::Normal));
  assert(ReactiveEncounter(EEvent::Dispute,EWeather::Clear,danger,0)==(danger>=35?EEvent::Patrol:EEvent::Dispute));
  assert(ReactiveEncounter(EEvent::Dispute,EWeather::Storm,danger,0)==EEvent::Rescue);
 }
 assert(RoutineRetryCount(0)==1&&RoutineRetryCount(6)==1&&RoutineRetryCount(-1)==1);
 assert(RoutineRetryAngle(1,0)==40.f&&RoutineRetryAngle(3,0)==-40.f);
 assert(RoutineRetryAngle(2,0)==0.f&&RoutineRetryAngle(4,1)==0.f);
 assert(RoutineRetryAngle(1,1)==-40.f&&RoutineRetryAngle(5,0)==65.f);
 assert(RegionalRoutineStepLimit(ERegionalRoutine::CautiousWork)==16.f);
 assert(RegionalRoutineStepLimit(ERegionalRoutine::GuardWatch)==32.f);
 assert(RegionalAllowsSocial(-1)&&RegionalAllowsSocial(101));
 assert(MoonfallRoadLandmarks::AllLandmarksSafe());
 assert(MoonfallRoadLandmarks::ArtProfilesSafe());
 static_assert(sizeof(MoonfallRoadLandmarks::ArtProfiles)/sizeof(MoonfallRoadLandmarks::ArtProfiles[0])==6);
 assert(MoonfallRoadLandmarks::ClearDungeonFootprint(-675.f));
 assert(!MoonfallRoadLandmarks::ClearDungeonFootprint(-1350.f));
 // Test direction in the middle of a region, not on the X=0 border.
 assert(RoadEncounterOffset(2500.f,-150.f)==-600.f);
 assert(RoadEncounterOffset(2500.f,150.f)==600.f);
 assert(RoadEncounterOffset(2500.f,0.f)==600.f);
 assert(RoadEncounterOffset(0.f,-150.f)==600.f);
 // Direction reverses at a border instead of discarding the encounter.
 assert(RoadEncounterOffset(-13520.f,150.f)==-600.f);
 assert(RoadEncounterOffset(-20240.f,-150.f)==600.f);
 assert(RoadEncounterOffset(20240.f,150.f)==-600.f);
 assert(RoadEncounterOffset(20250.f,0.f)==0.f);
 assert(RoadEncounterOffset(std::numeric_limits<float>::quiet_NaN(),0.f)==0.f);
 assert(RoadEncounterOffset(0.f,std::numeric_limits<float>::infinity())==0.f);
 assert(PauseResidentMotion(true,false,false,false));
 assert(PauseResidentMotion(true,true,true,false));
 assert(PauseResidentMotion(true,true,false,true));
 assert(PauseResidentMotion(false,true,false,false));
 assert(!PauseResidentMotion(false,true,true,false));
 assert(!PauseResidentMotion(false,true,false,true));
 assert(!PauseResidentMotion(false,false,false,false));
 assert(ResidentWindowCount(0)==0);
 assert(ResidentWindowCount(1)==1);
 assert(ResidentWindowCount(19)==19);
 assert(ResidentWindowCount(20)==20);
 assert(ResidentWindowCount(21)==20);
 assert(ResidentWindowCount(80)==20);
 assert(ResidentWindowIndex(0,0,0)==-1);
 assert(ResidentWindowIndex(60,19,80)==79);
 assert(ResidentWindowIndex(60,20,80)==0);
 // Only 20 of 80 residents are nearby: each must respond every pulse.
 int nearbyVisits[80]={};
 int nextCursor=0;
 for (int pulse=0;pulse<4;++pulse) {
  int updates=0;
  nextCursor=ProcessNearbyResidents(nextCursor,80,
    [](int i){return i%4==0;},
    [&](int i){++nearbyVisits[i];++updates;});
  assert(updates==20);
 }
 for(int i=0;i<80;++i)assert(nearbyVisits[i]==(i%4==0?4:0));
 // Crowded settlement: 40 nearby NPCs share the 20-slot budget fairly.
 int crowdedVisits[80]={};
 nextCursor=0;
 for (int pulse=0;pulse<4;++pulse) {
  int updates=0;
  nextCursor=ProcessNearbyResidents(nextCursor,80,
    [](int i){return i<40;},
    [&](int i){++crowdedVisits[i];++updates;});
  assert(updates==20);
 }
 for(int i=0;i<80;++i)assert(crowdedVisits[i]==(i<40?2:0));
 // Sparse/empty/invalid registries must not run any routines or divide by 0.
 int calls=0;
 assert(LocalCombatAwareness(0,150));
 assert(LocalCombatAwareness(699.0*699.0,-150));
 assert(!LocalCombatAwareness(700.0*700.0,0));
 assert(!LocalCombatAwareness(0,151));
 assert(!LocalCombatAwareness(-1,0));
 assert(!LocalCombatAwareness(0,std::numeric_limits<double>::quiet_NaN()));
 assert(ProcessNearbyResidents(17,0,
    [](int){return true;},[&](int){++calls;})==0);
 assert(ProcessNearbyResidents(0,80,
    [](int){return false;},[&](int){++calls;})==0);
 assert(calls==0);
 assert(RegionFromWorldX(-16875.f)==0);
 assert(RegionFromWorldX(0.f)==3);
 assert(RegionFromWorldX(16875.f)==5);
 assert(RegionFromWorldX(20250.f)==-1);
 assert(RegionFromWorldX(std::numeric_limits<float>::quiet_NaN())==-1);
 assert(ReactionFor(ERole::Guard,10.f)==EAlertReaction::HoldPost);
 assert(ReactionFor(ERole::Merchant,10.f)==EAlertReaction::SeekShelter);
 assert(ReactionFor(ERole::Citizen,84.f)==EAlertReaction::SeekShelter);
 assert(ReactionFor(ERole::Guard,85.f)==EAlertReaction::Normal);
 assert(ReactionFor(ERole::Citizen,-1.f)==EAlertReaction::Normal);
 assert(ReactionFor(ERole::Merchant,
     std::numeric_limits<float>::quiet_NaN())==EAlertReaction::Normal);
 assert(!ShouldRetireAmbient(99.f,100.f,false,false));
 assert(ShouldRetireAmbient(100.f,100.f,false,false));
 assert(!ShouldRetireAmbient(108.f,100.f,true,false));
 assert(!ShouldRetireAmbient(108.f,100.f,false,true));
 assert(ShouldRetireAmbient(108.f,100.f,false,false));
 assert(!ShouldRetireAmbient(
     std::numeric_limits<float>::quiet_NaN(),100.f,false,false));
 assert(!ShouldRetireAmbient(105.f,
     std::numeric_limits<float>::infinity(),false,false));
 assert(Phase(-1.f,360.f)==0);
 assert(Phase(std::numeric_limits<float>::infinity(),360.f)==0);
 assert(WeatherFor(4,0)==EWeather::Snow||WeatherFor(4,0)==EWeather::Fog);
 assert(ActivityFor(ERole::Merchant,0,EWeather::Storm)==EActivity::Shelter);
 assert(ActivityFor(ERole::Guard,3,EWeather::Rain)==EActivity::Patrol);
 assert(ActivityFor(ERole::Scout,0,EWeather::Clear)==EActivity::Travel);
 assert(!MayEncounter(2,true,true,false,false));
 assert(!MayEncounter(2,false,true,true,false));
 assert(!MayEncounter(2,false,true,false,true));
 assert(MayEncounter(2,false,true,false,false));
 for(int i=0;i<6;++i)for(int j=0;j<10;++j){
  const auto event=EncounterFor(i,j);
  assert(static_cast<int>(event)>=0&&static_cast<int>(event)<=4);
  const auto severe=EncounterForWeather(i,j,EWeather::Storm);
  assert(severe==EEvent::Patrol||severe==EEvent::Rescue);
  assert(EncounterForWeather(i,j,EWeather::Clear)==event);
 }
 for(int Minute=-1;Minute<=1440;++Minute)for(int W=0;W<6;++W)
  for(int Danger:{-1,0,34,35,64,65,100,101})for(int Victories=-1;Victories<=6;++Victories){
   const auto Weather=static_cast<EWeather>(W);
   const auto P=RoadMonsterProfile(Minute,Weather,Danger,Victories);
   const bool Night=Minute>=0&&Minute<1440&&(Minute<360||Minute>=1200)
     &&!Severe(Weather)&&Danger>=0&&Danger<=100&&Victories>=0&&Victories<5;
   assert(P.Nocturnal==Night);
   assert(P.Health==(Night?(Danger>=65?45.f:42.f):35.f));
   assert(P.Damage==(Night?(Danger>=65?5.f:4.5f):4.f));
 }
 return 0;
}
'''
        with tempfile.TemporaryDirectory() as d:
            source=Path(d)/"sim.cpp";exe=Path(d)/"sim"
            source.write_text(code)
            compiled = subprocess.run([compiler,"-std=c++17","-Wall","-Wextra","-Werror","-I",str(SRC),str(source),"-o",str(exe)],capture_output=True,text=True)
            self.assertEqual(compiled.returncode,0,compiled.stdout+"\n"+compiled.stderr)
            subprocess.run([str(exe)],check=True)
    def test_night_road_hunters_preserve_existing_encounter_budget(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split("void AMoonfallUnrealGameMode::SetDungeonSlotReady",1)[0]
        spawn=pulse.split("if (Event==MoonfallLivingSimulation::EEvent::Monster)",1)[1].split("// Deferred spawn sets bAmbientVisitor",1)[0]
        self.assertIn("CelestialMinute(Hero->GetCelestialClockSeconds())",spawn)
        self.assertIn("CurrentWeather,Danger,RegionalBossVictories[Region]",spawn)
        self.assertIn("Enemy->Health=RoadProfile.Health;",spawn)
        self.assertIn("RoadEncounterMonsterProfile(",spawn)
        self.assertIn("SupplyEvent!=Event,bRegionalDangerReady",spawn)
        self.assertIn("Enemy->AttackDamage=RoadProfile.Damage;",spawn)
        self.assertIn('if(RoadProfile.Nocturnal)Enemy->Tags.AddUnique(FName(TEXT("MoonfallNocturnalRoadHunter")))',spawn)
        self.assertLess(spawn.index("Enemy->Health=RoadProfile.Health;"),spawn.index("Enemy->FinishSpawning(SpawnTransform);"))
        self.assertEqual(spawn.count("SpawnActorDeferred<AMoonfallEnemy>"),1)
        self.assertLess(pulse.index("ReliefEncounter(SecurityEvent"),pulse.index("RoadEncounterMonsterProfile("))

    def test_morality_reactions_preserve_social_authority(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        mood=npc.split("EMoonfallNpcMood AMoonfallWorldNPC::GetEmotionalState(",1)[1].split("bool AMoonfallWorldNPC::TryTalk(",1)[0]
        self.assertLess(mood.index("ResolveMood("),mood.index("ApplyMoralityMood(BaseMood,"))
        self.assertIn("Hero->GetMoralityAlignment()",mood)
        self.assertIn("if(existing!=Mood::Calm)return existing;",policy)
        self.assertNotIn("SetTimer(",mood)
        self.assertNotIn("ChangeFactionReputation(",mood)

    def test_alignment_acknowledgement_preserves_contracts_and_warnings(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1].split("bool AMoonfallWorldNPC::OfferResidentQuest(",1)[0]
        reaction=talk.split("// Alignment acknowledgement supplements quest instructions",1)[1].split("LastSpokenLine = Reaction;",1)[0]
        self.assertIn('!bWarningSpoken&&!bAmbientVisitor&&bUsePersonalityRoutines&&Disposition==TEXT("Neutral")',reaction)
        self.assertIn("Bond>-15&&Bond<15",reaction)
        self.assertEqual(talk.count("bWarningSpoken=true;"),2)
        self.assertLess(talk.index("GetResidentQuestState(ResidentId) == 2"),talk.index("// Alignment acknowledgement"))
        for tier in ("Demonic","Corrupted","Virtuous","Divine"):
            self.assertIn("AlignmentTier::"+tier,reaction)
        self.assertIn("Reaction.ToString()+AlignmentLine",reaction)
        for token in ("SaveWorldProgress(","ChangeResidentBond(","SetTimer(","SetActorLocation("):
            self.assertNotIn(token,reaction)


    def test_morality_summary_uses_existing_reputation_header(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        summary=hud.split("// Moral alignment is distinct from faction standing.",1)[1].split("// Three clickable tabs",1)[0]
        self.assertIn("ClampAlignment(Hero->GetMoralityAlignment())",summary)
        self.assertIn("RankForAlignment(Alignment)",summary)
        self.assertIn("Alignment<0?Mid-Span:Mid",summary)
        self.assertIn("FMath::Abs(Alignment)/1000.f",summary)
        labels=hud.split("static const TCHAR* MoralityRankLabel(",1)[1].split("void AMoonfallCombatHUD::DrawHUD()",1)[0]
        self.assertIn("MoralityRankLabel(Rank)",summary)
        for label in ("Abyssal","Demonic","Fallen","Corrupted","Awakening","Neutral","Virtuous","Ascendant","Divine","Celestial"):
            self.assertIn('TEXT("'+label+'")',labels)
        self.assertIn('Morality: %s | %+d / 1000',summary)
        self.assertNotIn("SaveWorldProgress",summary)
        self.assertNotIn("SetTimer",summary)
        self.assertIn("const float PageTabTop = Top + 77.f;",hud)
        self.assertIn("const float StartY = Top + 123.f;",hud)


    def test_regional_crowns_and_dungeon_wall_art_are_visual_only(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        dungeon=(SRC/"MoonfallDungeonLayout.cpp").read_text()
        header=(SRC/"MoonfallDungeonLayout.h").read_text()
        self.assertIn("MoonfallRoadLandmarks::ArtProfiles[Zone]",arena)
        self.assertIn("Art.CrownHeight*100.f+Art.TipHeight*50.f",arena)
        self.assertIn("bool bEnableWallCrownArt = true;",header)
        for token in ("WallCrownArt->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
                      "WallCrownArt->SetCollisionResponseToAllChannels(ECR_Ignore)",
                      "WallCrownArt->SetGenerateOverlapEvents(false)",
                      "WallCrownArt->SetCastShadow(false)",
                      "WallCrownArt->SetCanEverAffectNavigation(false)",
                      "WallCrownArt->SetCullDistances(8000, 12000)",
                      "WallCrownArt->ClearInstances()",
                      "MoonfallRoadLandmarks::ArtProfiles[ZoneIndex]",
                      "FVector(X,Side*ChamberWidth*0.5f,300.f+Art.CrownHeight*50.f)"):
            self.assertIn(token,dungeon)
        self.assertEqual(dungeon.count("WallCrownArt->AddInstances("),1)

    def test_danger_changes_npc_activity_and_local_routines(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        activity=npc.split("FString AMoonfallWorldNPC::GetCurrentActivity() const {",1)[1].split(
            "bool AMoonfallWorldNPC::SharesRaceWith",1)[0]
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("ReactionFor(Role,Now-LastDangerAt)",activity)
        self.assertIn('return TEXT("On Alert")',activity)
        self.assertIn('return TEXT("Seeking Shelter")',activity)
        self.assertIn("ReactionFor(",movement)
        self.assertIn("EAlertReaction::SeekShelter",movement)
        self.assertIn("EAlertReaction::HoldPost",movement)
        self.assertIn("FVector Step=Target-GetActorLocation();",movement)
        self.assertIn("Step.GetClampedToMaxSize2D(RoutineStep)",movement)
        self.assertIn("EncounterForWeather(",mode)
        self.assertIn("WeatherFor(",mode)
        self.assertIn("secondsSinceDanger>=85.f",policy)
        self.assertNotIn("TActorIterator",movement)
        self.assertNotIn("SetTimer",movement)

    def test_alerted_residents_can_move_near_hero_without_interrupting_talk(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        npc_h=(SRC/"MoonfallWorldNPC.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("bool bInConversation=false",npc_h)
        self.assertIn("bool bInConversation, int32 HeroBond, bool bAllowLocalGuide, bool bHoldCompanion,double CelestialSeconds)",movement)
        self.assertIn("PauseResidentMotion(",movement)
        self.assertIn("bInConversation,bNearHero,bSheltering||bRegionalHome||bRoutineHome,bHoldPost||bRegionalWatch",movement)
        self.assertIn("if (MoonfallLivingSimulation::PauseResidentMotion(",movement)
        self.assertIn("inConversation || (nearHero && !sheltering && !holdingPost)",policy)
        self.assertIn("NPC->AdvanceLivingRoutine(Now,HeroLocation,",mode)
        self.assertIn("Hero->bResidentContextOpen && Hero->FocusedResident.Get()==NPC",mode)
        self.assertIn("Step.GetClampedToMaxSize2D(RoutineStep)",movement)
        self.assertNotIn("TActorIterator",movement)
        self.assertNotIn("SetTimer",movement)

    def test_v27_intent_uses_existing_pulse_and_saved_bond(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        header=(SRC/"MoonfallWorldNPC.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("const Action Intent=Decide(Context);",movement)
        self.assertIn("NPC->GetBondWithHero(Hero)",mode)
        self.assertIn("Context.trust=FMath::Clamp(HeroBond/100.f",movement)
        self.assertIn("bUsePersonalityRoutines=true",header)
        self.assertIn("if (bMerchant || bScout || bGuard || bInConversation) bRoutineHome=false;",movement)
        self.assertIn("bSheltering || bHoldPost || bRoutineHome",movement)
        self.assertLess(movement.index("PauseResidentMotion("),movement.index("AddActorWorldOffset("))
        self.assertNotIn("TActorIterator",movement)
        self.assertNotIn("SetTimer",movement)

    def test_citizen_routine_animation_preserves_movement_and_urgent_cues(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        helper=npc.split("void AMoonfallWorldNPC::UpdateRoutinePresentation(",1)[1].split(
            "void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[0]
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("NM_DedicatedServer",helper)
        self.assertIn("EMoonfallRigVisualTier::Minimal",helper)
        self.assertIn("if(Cue!=RequestedRoutinePresentationCue)",helper)
        self.assertIn("Now<NextRoutineCueAttemptAt&&NextRoutineCueAttemptAt-Now<=12.0",helper)
        self.assertIn("NextRoutineCueAttemptAt=Now+4.0;",helper)
        self.assertIn("NextRoutineCueAttemptAt=Now+12.0;",helper)
        self.assertLess(helper.index("if(Cue.IsNone()"),helper.index("PlayPresentationCue(Cue)"))
        self.assertLess(helper.index("NextRoutineCueAttemptAt=Now+4.0;"),helper.index("PlayPresentationCue(Cue)"))
        self.assertNotIn("SetTimer",helper)
        self.assertLess(helper.index("StopPresentationCue(Previous)"),helper.index("PlayPresentationCue(Cue)"))
        for cue in ("Sleep","Eat","Work","Socialize","Idle","Attentive","Guard.Watch","Scout.Survey"):
            self.assertIn('TEXT("Routine.'+cue+'")',movement)
        self.assertIn("!bInConversation&&!bHoldCompanion&&!bCompanionDowned&&!bSheltering&&!bHoldPost",movement)
        self.assertLess(movement.index("if(!bRoutinePresentationAllowed)UpdateRoutinePresentation(NAME_None)"),
                        movement.index("CharacterRig->PlayPresentationCue(Cue)"))
        self.assertIn("bRoutineHome&&!bAtHome?NAME_None:RoutineCue",movement)
        self.assertLess(movement.index("if (Step.SizeSquared2D()"),movement.index("UpdateRoutinePresentation(NAME_None);",movement.index("if (Step.SizeSquared2D()")))
        self.assertIn("bCitizenPresentation||bServicePresentation||bGuard||bScoutPresentation",movement)
        self.assertIn('if(LivingIntent==TEXT("On Duty"))RoutineCue=FName(TEXT("Routine.Guard.Watch"))',movement)
        self.assertIn('if(!bGuide&&(LivingIntent==TEXT("Working")||LivingIntent==TEXT("Idle")||LivingIntent==TEXT("Socializing")))',movement)
        self.assertIn('else if(!bGuide&&LivingIntent==TEXT("Ready to Talk"))',movement)
        self.assertIn("Regional==RegionRoutine::Normal",movement)
        self.assertIn("GestureVariant(Type,static_cast<unsigned>(MoonfallLivingSimulation::Phase(Now,60.f)),GetTypeHash(ResidentId))",movement)
        self.assertIn("if(CharacterRig->HasPresentationCue(Candidate))RoutineCue=Candidate;",movement)
        self.assertIn("Gesture Type=Gesture::None;",movement)
        self.assertIn("MoonfallNpcPolicy::NearbyHero(",movement)
        self.assertIn("HeroLocation.Z-GetActorLocation().Z",movement)
        self.assertIn("Context.playerNearby=bNearHero;",movement)
        self.assertIn("if(Type==Gesture::Attentive&&bNearHero)",movement)
        self.assertIn("BondGreeting(HeroBond,static_cast<unsigned>(MoonfallLivingSimulation::Phase(Now,60.f)),GetTypeHash(ResidentId))",movement)
        self.assertLess(movement.index("GestureVariant(Type"),movement.index("BondGreeting(HeroBond"))
        self.assertLess(movement.index("BondGreeting(HeroBond"),movement.index("PauseResidentMotion("))
        self.assertIn("ServiceCue(Service,ServicePhase,ResidentHash)",movement)
        self.assertIn("ServiceVariant(Service,ServicePhase,ResidentHash)",movement)
        self.assertLess(movement.index("ServiceCue(Service,ServicePhase,ResidentHash)"),movement.index("ServiceVariant(Service,ServicePhase,ResidentHash)"))
        self.assertLess(movement.index("if(bRoutinePresentationAllowed)"),movement.index("ServiceVariant(Service,ServicePhase,ResidentHash)"))
        self.assertLess(movement.index("if(bRoutinePresentationAllowed)"),movement.index("GestureVariant(Type"))
        self.assertLess(movement.index("GestureVariant(Type"),movement.index("PauseResidentMotion("))
        self.assertNotIn("SetTimer",movement)

    def test_v27_bounded_social_rumors(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        subsystem=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split(
            "void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[0]
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("TInlineAllocator<MoonfallLivingSimulation::ResidentBudget>> SocialCandidates",pulse)
        self.assertNotIn("SocialCandidates.Reserve(",pulse)
        self.assertIn("!bCombatNearby && !Hero->bResidentContextOpen && !bTalking",pulse)
        self.assertIn("TArrayView<const TWeakObjectPtr<AMoonfallWorldNPC>> Candidates",helper)
        self.assertEqual(helper.count("Speaker->GetActorLocation()"),1)
        self.assertIn("if (SpeakerLocation.ContainsNaN()) return;",helper)
        self.assertIn("!bCombatNearby && !Hero->bResidentContextOpen",pulse)
        self.assertIn("HeroLocation,false,180.f",pulse)
        self.assertIn("CombatPhase%1024",pulse)
        self.assertIn("Other->SettlementId==Speaker->SettlementId",helper)
        self.assertIn("Other->FactionId==Speaker->FactionId",helper)
        self.assertIn("CanExchangeSettlementNews(bSameSettlement,bSameFaction,Attitude,ListenerAttitude)",helper)
        self.assertLess(helper.index("CanExchangeSettlementNews("),helper.index("BestDistance=Distance;"))
        self.assertIn("Society->GetNpcRelationship(Speaker->ResidentId,Other->ResidentId,Attitude)",helper)
        self.assertLess(helper.index("if (Attitude<=-20) continue;"),helper.index("BestDistance=Distance;"))
        self.assertLess(helper.index("if (Attitude<=-20) continue;"),helper.index("Listener=Other;"))
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertNotIn("TActorIterator",helper)
        self.assertNotIn("SetTimer",helper)
        self.assertIn("Society->ShareUsefulRumor",helper)
        self.assertLess(helper.index("FindUsefulRumor("),helper.index("BestDistance=Distance;"))
        self.assertLess(helper.index("LineTraceSingleByChannel("),helper.index("Society->ShareUsefulRumor"))
        self.assertIn("if (!Society->ShareUsefulRumor",helper)
        self.assertLess(helper.index("Society->ShareUsefulRumor"),helper.index("OnAmbientNewsShared("))
        self.assertNotIn("OnDialogueStarted(",helper)
        self.assertNotIn("LastSpokenLine",helper)
        self.assertIn("BestSpeakerTrust=Attitude;",helper)
        self.assertIn("BestListenerTrust=ListenerAttitude;",helper)
        self.assertIn("AmbientNewsTone(BestSpeakerTrust,BestListenerTrust,BestPriority)",helper)
        self.assertLess(helper.index("Society->ShareUsefulRumor"),helper.index("Speaker->LastAmbientNewsLine="))
        self.assertLess(helper.index("Speaker->LastAmbientNewsLine="),helper.index("OnAmbientNewsShared("))
        self.assertNotIn("AdjustNpcRelationship(",helper)
        self.assertIn("if(!bHasNews&&((bPriorityTurn",helper)
        self.assertIn("CanAmbientBanter(bSameSettlement,Attitude,ListenerAttitude,BanterElapsed(Speaker))",helper)
        self.assertIn("BanterElapsed(Other)<30.0",helper)
        self.assertIn("if(BestTier==0)",helper)
        self.assertLess(helper.index("LineTraceSingleByChannel("),helper.index("OnAmbientBanter("))
        self.assertLess(helper.index("Listener->LastAmbientBanterAt=SocialNow;"),helper.index("OnAmbientBanter("))
        self.assertLess(helper.index("OnAmbientBanter("),helper.index("Society->ShareUsefulRumor"))
        selector=subsystem.split("FName UMoonfallLivingWorldSubsystem::FindUsefulRumor(",1)[1].split(
            "bool UMoonfallLivingWorldSubsystem::GetNearbyCombatReport(",1)[0]
        self.assertNotIn("StoreRumor(",selector)
        self.assertNotIn("RelayRumor(",selector)
        self.assertIn("Known->Confidence>=Confidence",selector)
        self.assertIn("return BestId;",selector)
        share=subsystem.split("bool UMoonfallLivingWorldSubsystem::ShareUsefulRumor(",1)[1].split(
            "bool UMoonfallLivingWorldSubsystem::ReportWitnessToGuard(",1)[0]
        self.assertIn("Attitude<=-20||ListenerAttitude<=-20",selector)
        self.assertIn("!MoonfallRumorMemory::Live(Time,R.ExpiresAt)",selector)
        self.assertIn("!MoonfallRumorMemory::OrdinaryRelay(R.bCrime,R.bWitnessReport,R.Confidence,R.Hops)",selector)
        self.assertIn("Known->bDirectWitness||Known->bWitnessReport||Known->Confidence>=Confidence",selector)
        rumor_policy=(SRC/"MoonfallRumorMemoryPolicy.h").read_text()
        self.assertIn("Expiry>Now",rumor_policy)
        self.assertIn("!Crime&&!Report",rumor_policy)
        self.assertLess(share.index("FindUsefulRumor(Speaker,Listener)"),share.index("RelayRumor(Speaker,Listener,BestId)"))

    def test_v27_news_trust_requires_new_successful_transfer(self):
        subsystem=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        header=(SRC/"MoonfallLivingWorldSubsystem.h").read_text()
        share=subsystem.split("bool UMoonfallLivingWorldSubsystem::ShareUsefulRumor(",1)[1].split(
            "void UMoonfallLivingWorldSubsystem::CreditUsefulNews(",1)[0]
        credit=subsystem.split("void UMoonfallLivingWorldSubsystem::CreditUsefulNews(",1)[1].split(
            "FName UMoonfallLivingWorldSubsystem::FindUsefulRumor(",1)[0]
        self.assertIn("const bool bAlreadyKnown=GetRumor(Listener,BestId,Previous)",share)
        self.assertIn("if(!RelayRumor(Speaker,Listener,BestId))return false;",share)
        self.assertIn("if(!bAlreadyKnown&&GetRumor(Listener,BestId,Received)",share)
        self.assertIn('!BestId.ToString().StartsWith(TEXT("MoralAid_"))',share)
        self.assertIn('!BestId.ToString().StartsWith(TEXT("MoralThreat_"))',share)
        self.assertLess(share.index("if(!RelayRumor"),share.index("CreditUsefulNews("))
        session=(SRC/"MoonfallNpcSocialSessionSubsystem.h").read_text()
        self.assertIn("LastAmbientTrustAt=-1.0",session)
        self.assertIn("FPlatformTime::Seconds()",credit)
        self.assertIn("Session->Relationships",credit)
        self.assertIn("Time-R.LastAmbientTrustAt",credit)
        self.assertIn("AmbientTrustDelta(R.Score,Confidence,Elapsed)",credit)
        self.assertIn("AdjustNpcRelationship(Listener,Speaker,Delta)",credit)
        self.assertNotIn("ChangeResidentBond",credit)

    def test_v27_relationship_session_survives_world_teardown(self):
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        world_h=(SRC/"MoonfallLivingWorldSubsystem.h").read_text()
        session=(SRC/"MoonfallNpcSocialSessionSubsystem.h").read_text()
        teardown=(SRC/"MoonfallNpcSocialSessionSubsystem.cpp").read_text()
        self.assertIn("public UGameInstanceSubsystem",session)
        self.assertIn("TMap<FName,TArray<FRelationship>> Relationships",session)
        self.assertNotIn("TMap<FName,TArray<FRelationship>> Relationships",world_h)
        self.assertIn("GetWorld()->GetGameInstance()",world)
        self.assertIn("GetSubsystem<UMoonfallNpcSocialSessionSubsystem>()",world)
        self.assertIn("if(!CanWrite())return nullptr;",world)
        self.assertIn("GetNetMode()!=NM_Client",world)
        world_end=world.split("void UMoonfallLivingWorldSubsystem::Deinitialize()",1)[1]
        self.assertNotIn("Relationships.Reset()",world_end)
        for local in ("Knowledge.Reset()","Observations.Reset()","Encounters.Reset()"):
            self.assertIn(local,world_end)
        self.assertIn("Relationships.Reset()",teardown)
        reset=world.split("bool UMoonfallLivingWorldSubsystem::ResetNpcSocialSession()",1)[1].split(
            "bool UMoonfallLivingWorldSubsystem::GetNpcRelationship",1)[0]
        self.assertIn("if(!Session->ResetLedger())return false;",reset)
        self.assertNotIn("SaveGameToSlot",world)

    def test_v27_durable_social_save_isolated_validated_and_rotated(self):
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        session=(SRC/"MoonfallNpcSocialSessionSubsystem.cpp").read_text()
        schema=(SRC/"MoonfallNpcSocialSave.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("WorldType==EWorldType::Game&&GetWorld()->GetNetMode()==NM_Standalone",world)
        self.assertIn("SocialMemory->FlushSocialMemory()",mode)
        self.assertIn("Session->bDirty=true",world)
        self.assertIn('TEXT("MoonfallNpcSocial_A")',session)
        self.assertIn('TEXT("MoonfallNpcSocial_B")',session)
        self.assertIn("UPROPERTY(SaveGame) int32 Version=1",schema)
        load=session.split("void UMoonfallNpcSocialSessionSubsystem::InitializePersistence",1)[1].split(
            "bool UMoonfallNpcSocialSessionSubsystem::Flush",1)[0]
        for check in ("Save->Version!=1","Save->Generation<=0","MaxObservers*MaxPerObserver",
                      "Entry.Observer==Entry.Other","Entry.Score<-100","Entry.Score>100",
                      "List->ContainsByPredicate","Save->Generation>Generation",
                      "bAnyExisting&&!bFoundValid","FPlatformTime::Seconds()"):
            self.assertIn(check,load)
        flush=session.split("bool UMoonfallNpcSocialSessionSubsystem::Flush",1)[1].split(
            "bool UMoonfallNpcSocialSessionSubsystem::ResetLedger",1)[0]
        self.assertIn("if(bWriteBlocked)return false;",flush)
        self.assertIn("if(!bDirty)return true;",flush)
        self.assertIn("Time-LastSaveAttempt<60.0",flush)
        self.assertIn("ActiveSlot==0?1:0",flush)
        self.assertLess(flush.index("SaveGameToSlot"),flush.index("ActiveSlot=NextSlot"))
        reset=session.split("bool UMoonfallNpcSocialSessionSubsystem::ResetLedger",1)[1]
        self.assertIn("if(Flush(true))return true;",reset)
        self.assertIn("Relationships=MoveTemp(Previous)",reset)
        self.assertIn("bDirty=bWasDirty",reset)
        self.assertNotIn("MoonfallWorldSlot",session)
        self.assertNotIn("SetTimer",session)

    def test_v27_emotional_state_preserves_quest_and_dialogue_authority(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        header=(SRC/"MoonfallWorldNPC.h").read_text()
        mood=npc.split("EMoonfallNpcMood AMoonfallWorldNPC::GetEmotionalState(",1)[1].split(
            "bool AMoonfallWorldNPC::TryTalk(",1)[0]
        self.assertIn("MoonfallWorldPolicy::ResolveMood",mood)
        self.assertIn("GetNearbyCombatReport",mood)
        self.assertIn("Now-LastDangerAt<85.f",mood)
        self.assertIn("GetBondWithHero(Hero)",mood)
        self.assertIn("GetFactionReputation(FactionId)",mood)
        self.assertIn("EMoonfallNpcMood LastConversationMood",header)
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1].split(
            "bool AMoonfallWorldNPC::OfferResidentQuest(",1)[0]
        self.assertLess(talk.index("CanHeroInteract(Hero)"),talk.index("LastConversationMood=GetEmotionalState"))
        self.assertLess(talk.index("LastConversationMood==EMoonfallNpcMood::Warm"),talk.index("SupportsResidentContract"))
        preview, ordinary = talk.split("InteractionCount = FMath::Min(InteractionCount + 1, 1000000);",1)
        self.assertIn('GetAuthGameMode<AMoonfallNorthPreviewGameMode>()',preview)
        self.assertIn("if (!IsValid(Preview) || Hero->bWaterSwimming) return false;",preview)
        self.assertNotIn("AcceptResidentQuest(",preview)
        self.assertLess(ordinary.index("LastConversationMood=GetEmotionalState"),ordinary.index("OnDialogueStarted"))
        self.assertNotIn("ChangeResidentBond(",mood)
        self.assertNotIn("WitnessNearbyDanger(",mood)

    def test_v27_local_scout_guidance_is_safe_and_bounded(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("bool bGuideBudgetUsed=false",pulse)
        self.assertIn("!bGuideBudgetUsed",pulse)
        self.assertIn("if(bGuide)bGuideBudgetUsed=true",pulse)
        self.assertIn("Hero->GetFactionReputation(NPC->FactionId)",pulse)
        self.assertIn("const bool bGuideSafe=!bCombatNearby",pulse)
        for menu in ("bInventoryOpen","bOptionsOpen","bAtlasOpen","bCharacterStatsOpen",
                     "bSpellBookOpen","bResidentContextOpen"):
            self.assertIn("!Hero->"+menu,pulse)
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("bAllowLocalScoutGuidance",movement)
        self.assertIn("Alert==MoonfallLivingSimulation::EAlertReaction::Normal",movement)
        self.assertIn("FMath::Clamp(Distance-240.0,0.0,180.0)",movement)
        self.assertIn("Hit.ImpactNormal.Z<0.7",movement)
        self.assertIn("FMath::Abs(Hit.ImpactPoint.Z-ExistingGround.ImpactPoint.Z)>10.0",movement)
        self.assertIn("Step.GetClampedToMaxSize2D(RoutineStep)",movement)
        self.assertNotIn("SetActorLocation(",movement)
        self.assertNotIn("MoveToLocation(",movement)

    def test_solo_recruitment_and_attachment_disabled(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        recruit=mode.split("bool AMoonfallUnrealGameMode::RecruitLocalCompanion(",1)[1].split("\n}",1)[0]
        attach=mode.split("void AMoonfallUnrealGameMode::AttachCompanionParty(",1)[1].split("\n}",1)[0]
        self.assertIn("return false;",recruit)
        self.assertNotIn("CommitCompanionParty",recruit)
        self.assertNotIn("LocalCompanion=Resident",attach)
        self.assertNotIn("SetTimer(",attach)

    def test_npc_interaction_rejects_invalid_state_before_visibility_trace(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        body=npc.split("bool AMoonfallWorldNPC::CanHeroInteract(",1)[1].split("\n}",1)[0]
        before_trace=body.split("LineTraceSingleByChannel(",1)[0]
        for guard in ("Hero->GetWorld()!=GetWorld()", "GetWorld()->IsPaused()", "IsActorBeingDestroyed()",
                      "Hero->IsActorBeingDestroyed()", "!FMath::IsFinite(Hero->Health)",
                      "Hero->Health <= 0.f", "Hero->bAtlasOpen", "Hero->bTalentWebOpen",
                      "!FMath::IsFinite(InteractRange)"):
            self.assertIn(guard,before_trace)
        self.assertIn("const float Range = FMath::Clamp(InteractRange, 50.f, 400.f);",body)
        self.assertNotIn(": 240.f",body)

    def test_solo_hud_has_no_party_health_or_stance(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        for token in ("GetLocalCompanionForHero(Hero)","Scout->CompanionHealth",'TEXT("Revive companion")'):
            self.assertNotIn(token,hud)

    def test_v27_companion_menu_uses_shared_geometry_and_dispatch(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        mouse=hero.split("void AMoonfallHeroPawn::ResidentContextMouseClick()",1)[1].split(
            "void AMoonfallHeroPawn::TalkToNearestNPC()",1)[0]
        panel=hud.split("// Native Canvas resident menu.",1)[1].split("if (Hero->bAtlasOpen)",1)[0]
        for shared in ("GetResidentContextRowCount()","GetResidentContextPanelHeight(",
                       "GetResidentContextActionBounds(","Bounds.IsInsideOrOn("):
            self.assertIn(shared,mouse)
            self.assertIn(shared,panel)
        bounds=hero.split("FBox2D AMoonfallHeroPawn::GetResidentContextActionBounds(",1)[1].split("\n}",1)[0]
        self.assertIn("GetResidentContextRowPitch(PanelHeight)",bounds)
        self.assertIn("Row<2?0:Row>=7?6:Row-1",bounds)
        self.assertIn("PanelWidth-34.f",bounds)
        self.assertIn("122.f+VisualRow*Pitch",bounds)
        self.assertIn("Y+Pitch-10.f",bounds)
        nav=hero.split("bool AMoonfallHeroPawn::NavigateResidentContextHorizontal(",1)[1].split("\n}",1)[0]
        self.assertIn("ResidentContextSelection==1||ResidentContextSelection==8",nav)
        self.assertIn("ResidentContextSelection==0||ResidentContextSelection==7",nav)
        self.assertIn("!bResidentMerchantMenu||bResidentVaultMenu||MerchantTradeMode!=0",nav)
        self.assertNotIn("ChooseResidentContextAction",nav)
        self.assertIn("NavigateResidentContextHorizontal(-1);return;",hero)
        self.assertIn("NavigateResidentContextHorizontal(1);return;",hero)
        self.assertIn("ChooseResidentContextAction(Row)",mouse)
        self.assertIn("HasResidentContextPointerSurface(Width,Height)",mouse)
        self.assertIn("Hero->HasResidentContextPointerSurface(Canvas->SizeX,Canvas->SizeY)",panel)
        self.assertLess(mouse.index("HasResidentContextPointerSurface(Width,Height)"),mouse.index("ChooseResidentContextAction(Row)"))
        self.assertIn("GetResidentContextRowPitch(GetResidentContextPanelHeight(ViewportHeight)) >= 32.f",hero)
        self.assertIn("ViewportWidth >= 284.f && ViewportHeight >= 294.f",hero)
        self.assertIn("!FMath::IsFinite(MouseX) || !FMath::IsFinite(MouseY)",mouse)
        self.assertIn("(ResidentContextSelection + 1) % GetResidentContextRowCount()",hero)
        self.assertIn("(ResidentContextSelection + GetResidentContextRowCount() - 1) % GetResidentContextRowCount()",hero)
        choose=hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[1].split(
            "// Bounded, persistent faction relationship API.",1)[0]
        self.assertLess(choose.index("CanHeroInteract(this)"),choose.index("ReportScoutDeeds(Resident)"))
        self.assertNotIn("RecruitLocalCompanion",choose)
        self.assertNotIn("bResidentCompanionMenu=true",choose)
        self.assertIn('TEXT("Report deeds")',panel)
        self.assertIn('TEXT("Back")',panel)
        self.assertIn('TEXT("Close")',panel)

    def test_v27_companion_cover_preserves_defensive_authority(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        cover=mode.split("float AMoonfallUnrealGameMode::ConsumeLocalCompanionCover(",1)[1].split(
            "bool AMoonfallUnrealGameMode::CanReceiveCompanionAttack(",1)[0]
        for guard in ("IsLocalCompanionOwner(Hero)","LocalCompanionStance!=EMoonfallCompanionStance::Follow",
                      "Scout->GetBondWithHero(Hero)<60","GetFactionReputation(Scout->FactionId)<0",
                      "MoonfallLivingSimulation::Severe","FVector::DotProduct(ToSource,ToScout)<0.5",
                      "MoonfallWorldPolicy::CompanionCover","Now-LastCompanionCoverAt"):
            self.assertIn(guard,cover)
        self.assertEqual(cover.count("LineTraceSingleByChannel("),1)
        self.assertLess(cover.index("LineTraceSingleByChannel("),cover.index("LastCompanionCoverAt=Now"))
        self.assertNotIn("TakeMeleeDamage",cover)
        self.assertNotIn("TakeSpellDamage",cover)
        damage=hero.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)",1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality()",1)[0]
        self.assertNotIn("ConsumeLocalCompanionCover(",damage)
        self.assertLess(damage.index("OnGuardImpact("),damage.index("Health = FMath::Max(0.f, Health - DamageAfterGuard)"))

    def test_v27_companion_strike_uses_recent_player_target_and_cannot_kill(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split(
            "bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        for condition in ("IsLocalCompanionOwner(Hero)","EMoonfallCompanionStance::Follow",
                          "GetRecentCompanionAssistTarget(Age)","CanCompanionStrike(Age,Now-LastCompanionStrikeAt",
                          "Enemy->bBoss||Enemy->bElite","Scout->GetBondWithHero(Hero)<60",
                          "Hero->bTalentWebOpen","LineTraceSingleByChannel"):
            self.assertIn(condition,strike)
        self.assertNotIn("TActorIterator",strike)
        self.assertNotIn("SetTimer",strike)
        self.assertLess(strike.index("LastCompanionStrikeAt=Now"),strike.index("TryCompanionSupportStrike(StrikeDamage)"))
        self.assertIn("if (bCombatNearby) TryLocalCompanionStrike(Hero,Now);",mode)
        self.assertIn("RecentCompanionAssistTarget=Enemy;RecentCompanionAssistHitAt=Time;",hero)
        self.assertIn("RecentCompanionAssistTarget=Enemy;RecentCompanionAssistHitAt=Now;",hero)
        native=enemy.split("bool AMoonfallEnemy::TryCompanionSupportStrike(float Amount)",1)[1].split(
            "void AMoonfallEnemy::TakeMeleeDamage(",1)[0]
        for condition in ("Health<=Amount","Amount>10.f","bPostureFinisherAvailable","Now<PostureBrokenUntil",
                          "bBoss||bElite","TakeMeleeDamage(Amount)"):
            self.assertIn(condition,native)

    def test_v27_companion_rank_uses_earned_bond_without_new_save_state(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("CompanionRank(Scout->GetBondWithHero(Hero))",mode)
        self.assertIn("CompanionStrikeDamage(Rank,Role)",mode)
        self.assertIn("TryCompanionSupportStrike(StrikeDamage)",mode)
        self.assertNotIn("CompanionRank(Resident->GetBondWithHero(Hero))",hud)
        self.assertNotIn("Bond rank %d / 3",hud)
        self.assertIn("EndGuard();\n  RecentCompanionAssistTarget.Reset()",hero)

    def test_v27_companion_specialization_is_explicit_and_trust_gated(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        role=mode.split("bool AMoonfallUnrealGameMode::SetLocalCompanionRole(",1)[1].split(
            "bool AMoonfallUnrealGameMode::DismissLocalCompanion(",1)[0]
        for guard in ("IsLocalCompanionOwner(Hero)","IsRecentlyInCombatForAmbientAI()",
                      "CanHeroInteract(Hero)","Rank<2","GetFactionReputation"):
            self.assertIn(guard,role)
        self.assertIn("LocalCompanionRole=Role",role)
        self.assertNotIn("Mode->SetLocalCompanionRole(this,Next)",hero)
        self.assertNotIn('TEXT("Balanced | Switch to Protector")',hud)
        self.assertNotIn('TEXT("Protector | Switch to Striker")',hud)
        self.assertNotIn('TEXT("Striker | Switch to Balanced")',hud)

    def test_v27_veteran_perks_are_earned_and_preserve_posture_authority(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        self.assertIn("if(rank!=3)return CompanionPerk::None;",policy)
        for perk in ("Fieldcraft","ShieldExpert","Precision"):
            self.assertIn("CompanionPerk::"+perk,policy)
            self.assertNotIn("CompanionPerk::"+perk,hud)
        self.assertIn("elapsed+TrainingRecovery<CompanionCoverCooldown(rank,role)",policy)
        self.assertIn("Range=CompanionCoverRange(rank,role)",policy)
        self.assertIn("Range=CompanionStrikeRange(rank,role)",policy)
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split(
            "bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        self.assertIn("CompanionExtraPosture(Rank,Role)",strike)
        self.assertLess(strike.index("if(!Enemy->TryCompanionSupportStrike(StrikeDamage))return;"),
                        strike.index("Enemy->ApplyPostureDamage(ExtraPosture)"))
        self.assertIn("!Enemy->bPostureFinisherAvailable&&FMath::IsFinite(Enemy->PostureBrokenUntil)&&Now>=Enemy->PostureBrokenUntil",strike)
        self.assertIn("Enemy->Health>0.f",strike)
        self.assertIn("!Enemy->bBoss&&!Enemy->bElite",strike)
        self.assertNotIn("CompanionRank==3",hud)

    def test_solo_resident_menu_has_no_companion_talent_page(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertNotIn("bResidentCompanionTalents=true",hero)
        self.assertNotIn("COMPANION TALENTS | Select a path",hud)
        self.assertIn("345.f+53.f*(GetResidentContextVisualRowCount()-3)",hero)
        self.assertIn("FString Names[9]",hud)

    def test_v27_companion_training_budget_prerequisites_and_ui(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        train=mode.split("bool AMoonfallUnrealGameMode::TrainLocalCompanionTalent(",1)[1].split(
            "bool AMoonfallUnrealGameMode::ResetLocalCompanionTalents(",1)[0]
        for guard in ("IsLocalCompanionOwner(Hero)","IsRecentlyInCombatForAmbientAI()",
                      "CanHeroInteract(Hero)","GetFactionReputation","TrainCompanion(LocalCompanionTraining"):
            self.assertIn(guard,train)
        self.assertIn("if(Next==LocalCompanionTraining)return false;",train)
        self.assertIn("LocalCompanionTraining=Next",train)
        self.assertIn("CompanionNodeCount=9",policy)
        self.assertIn("CompanionPointsSpent(mask)>=CompanionPointBudget(rank)",policy)
        self.assertIn("CompanionNodeRank(mask,node-1)>0",policy)
        self.assertIn("CompanionPointsSpent(mask)>CompanionPointBudget(rank)",policy)
        self.assertNotIn("TrainingMode->TrainLocalCompanionTalent(this",hero)
        self.assertNotIn("TrainingMode->ResetLocalCompanionTalents(this)",hero)
        self.assertNotIn('TEXT("Train active path")',hud)
        self.assertNotIn('TEXT("Refund all training")',hud)
        self.assertNotIn("TRAINING | %d / %d points spent",hud)
        self.assertIn("ActiveCompanionTraining(LocalCompanionTraining,Rank,Role,7)",mode)

    def test_v27_companion_profiles_are_saved_validated_and_transactional(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("Version = 17",save)
        self.assertIn("TMap<FName,int32> CompanionProfiles",save)
        self.assertIn("Save->CompanionProfiles = CompanionProfiles;",hero)
        self.assertIn("CompanionProfiles.Reset();",hero)
        self.assertIn("if(Save->Version>=14)CompanionProfiles=Save->CompanionProfiles;",hero)
        self.assertIn("Save->CompanionProfiles.Num()>MoonfallQuestJournal::ResidentCount",hero)
        self.assertIn("CompanionProfiles.Num()>MoonfallQuestJournal::ResidentCount",hero)
        transaction=hero.split("bool AMoonfallHeroPawn::CommitCompanionProfile(",1)[1].split(
            "bool AMoonfallHeroPawn::ChangeResidentBond(",1)[0]
        self.assertIn("HasAuthority()",transaction)
        self.assertIn("IsNamedMoonfallResident(ResidentId)",transaction)
        self.assertIn("ValidCompanionProfile(Profile)",transaction)
        self.assertIn("if(!SaveWorldProgress())",transaction)
        self.assertIn("CompanionProfiles.Add(ResidentId,static_cast<int32>(Previous))",transaction)
        recruit=mode.split("bool AMoonfallUnrealGameMode::RecruitLocalCompanion(",1)[1].split(
            "float AMoonfallUnrealGameMode::ConsumeLocalCompanionCover(",1)[0]
        self.assertNotIn("Hero->GetCompanionProfile(Resident->ResidentId)",recruit)
        self.assertNotIn("Profile&MoonfallWorldPolicy::CompanionTrainingMask",recruit)
        for method,next_method,mutation in (
            ("SetLocalCompanionRole","TrainLocalCompanionTalent","LocalCompanionRole=Role"),
            ("TrainLocalCompanionTalent","ResetLocalCompanionTalents","LocalCompanionTraining=Next"),
            ("ResetLocalCompanionTalents","DismissLocalCompanion","LocalCompanionTraining=0")):
            section=mode.split("bool AMoonfallUnrealGameMode::"+method+"(",1)[1].split(
                "bool AMoonfallUnrealGameMode::"+next_method+"(",1)[0]
            self.assertLess(section.index("CommitCompanionProfile"),section.index(mutation))

    def test_relationship_writes_validate_raw_records_and_preserve_zero_entries(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        for method, guard, mutation, rollback in (
            ("ChangeResidentBond", "if(Previous<-100||Previous>100)return false;",
             "ResidentBonds.Add(ResidentId, Next)", "if (!bHadBond) ResidentBonds.Remove(ResidentId);"),
            ("ChangeFactionReputation", "if(OldValue<-100||OldValue>100)return false;",
             "FactionReputation.Add(Faction, NewValue)", "if (!bHadReputation) FactionReputation.Remove(Faction);"),
            ("CommitCompanionProfile", "if(StoredProfile&&(*StoredProfile<=0||!MoonfallWorldPolicy::ValidCompanionProfile",
             "CompanionProfiles.Remove(ResidentId)", "CompanionProfiles.Add(ResidentId,static_cast<int32>(Previous))"),
        ):
            with self.subTest(method=method):
                body=hero.split("bool AMoonfallHeroPawn::"+method+"(",1)[1].split("\n}",1)[0]
                self.assertLess(body.index(guard),body.index(mutation))
                self.assertIn(rollback,body.split("SaveWorldProgress()",1)[1])

    def test_v27_scout_deeds_are_earned_once_and_mood_compiles(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        deeds=hero.split("bool AMoonfallHeroPawn::ReportScoutDeeds(",1)[1].split(
            "uint32 AMoonfallHeroPawn::GetCompanionProfile(",1)[0]
        for guard in ("HasAuthority()","Resident->CanHeroInteract(this)","IsRecentlyInCombatForAmbientAI()",
                      "GetTotalDefeatedDungeonBosses()","GetResidentQuestState(Resident->ResidentId)==2",
                      "GetFactionReputation(Resident->FactionId)","IsNamedMoonfallResident(Resident->ResidentId)",
                      "Target>Current&&ChangeResidentBond(Resident->ResidentId,Target-Current)"):
            self.assertIn(guard,deeds)
        self.assertIn("const bool bReported=ReportScoutDeeds(Resident);",hero)
        self.assertIn('TEXT("Report deeds")',hud)
        self.assertIn("const auto SocialMood=MoonfallWorldPolicy::ResolveMood",npc)
        self.assertIn("const auto BaseMood=MoonfallWorldPolicy::ApplyResidentMemoryMood(SocialMood,Memory)",npc)
        self.assertIn("auto ResolvedMood=MoonfallWorldPolicy::ApplyMoralityMood(BaseMood,",npc)
        self.assertIn("if(ResolvedMood==Mood::Calm&&IsValid(Hero)&&Hero->GetWorld()==GetWorld()",npc)
        self.assertIn("switch(ResolvedMood)",npc)
        self.assertNotIn("const auto Mood=MoonfallWorldPolicy::ResolveMood",npc)
        guide=mode.split("const bool bGuideSafe=",1)[1].split("NextResidentPulseIndex=",1)[0]
        self.assertIn("!Hero->bTalentWebOpen",guide)
        self.assertNotIn("FocusedResident.IsValid()",guide)

    def test_v27_follower_navigation_commands_and_recovery(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertNotIn("PulseFollower,0.2f,true",mode)
        self.assertIn("ClearTimer(FollowerPulseTimer)",mode)
        self.assertIn("if(bRecruited||ReturningCompanion.Get()==NPC)return;",mode)
        self.assertIn("AdvanceFollowerToward(Hero->GetActorLocation(),Now,180.f)",mode)
        self.assertIn("AdvanceFollowerToward(Returning->AuthoredHomeLocation,Now,40.f)",mode)
        self.assertIn("AdvanceFollowerToward(OrderedFollowerDestination,Now,45.f)",mode)
        self.assertIn("NextFollowerPathAt=Now+1.f",npc)
        self.assertIn("FindPathToLocationSynchronously",npc)
        self.assertIn("Ground.ImpactNormal.Z<0.65",npc)
        self.assertIn("AddActorWorldOffset(Move,true)",npc)
        self.assertIn("Scout->CompanionHealth-Cover",mode)
        self.assertIn("Scout->bCompanionDowned=true",mode)
        self.assertIn("Scout->CompanionHealth=50.f",mode)
        self.assertNotIn("Mode->OrderCompanionMove(this",hero)
        self.assertNotIn("Mode->ReviveLocalCompanion(this)",hero)
        self.assertNotIn('TEXT("Move ahead")',hud)
        self.assertNotIn('TEXT("Revive companion")',hud)

    def test_v27_companion_equipment_transfer_is_owned_and_transactional(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("Version = 17",save)
        self.assertIn("TMap<FName,FMoonfallCompanionGearRecord> CompanionGear",save)
        self.assertIn("Save->CompanionGear = CompanionGear;",hero)
        self.assertIn("Save->CompanionGear.Num()>MoonfallQuestJournal::ResidentCount",hero)
        self.assertIn("if(Save->Version>=15)CompanionGear=Save->CompanionGear;",hero)
        trade=hero.split("bool AMoonfallHeroPawn::TradeCompanionGear(",1)[1].split(
            "uint32 AMoonfallHeroPawn::GetCompanionProfile(",1)[0]
        for guard in ("HasAuthority()","CanHeroInteract(this)","IsRecentlyInCombatForAmbientAI()",
                      "Mode->GetLocalCompanion()!=Resident","CanRemoveFullCopy(Code,Worn,","ProtectedCodes.Contains(Code)","!HasBagRoom()"):
            self.assertIn(guard,trade)
        self.assertIn("InventoryItemCodes.RemoveAt(Index)",trade)
        self.assertIn("InventoryItemCodes.Add(Old)",trade)
        self.assertIn("if(!SaveWorldProgress())",trade)
        self.assertIn("InventoryItemCodes=PreviousBag",trade)
        self.assertIn("CompanionGear.Add(Id,Previous)",trade)
        self.assertNotIn("TradeCompanionGear(Resident,Choice%3,Choice>=3)",hero)
        self.assertIn('TEXT("Trade equipment")',hud)
        self.assertIn("GetCompanionGearTier(Scout->ResidentId,0)",mode)
        self.assertIn("GetCompanionGearTier(Scout->ResidentId,1)",mode)

    def test_v27_companion_threat_is_event_driven_and_bounded(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        self.assertIn("TWeakObjectPtr<AMoonfallEnemy> CompanionThreat",header)
        self.assertIn("!bBoss&&!bElite&&!bSanctuaryPractice&&bCanSeeHero",enemy)
        self.assertIn("Mode->ReportCompanionThreat(Hero,this,Now)",enemy)
        report=mode.split("void AMoonfallUnrealGameMode::ReportCompanionThreat(",1)[1].split(
            "void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[0]
        for guard in ("IsLocalCompanionOwner(Hero)","Enemy->bBoss||Enemy->bElite",
                      "LocalCompanion->bCompanionDowned","CanReportCompanionThreat",
                      "Now-CompanionThreatAt<=2.f","CompanionThreat=Enemy;CompanionThreatAt=Now"):
            self.assertIn(guard,report)
        self.assertNotIn("TActorIterator",report)
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split(
            "bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        self.assertLess(strike.index("GetRecentCompanionAssistTarget(Age)"),strike.index("Enemy=CompanionThreat.Get()"))
        self.assertIn("Age<0.f||Age>2.f",strike)
        self.assertIn("Enemy->TryCompanionSupportStrike(StrikeDamage)",strike)
        self.assertIn("LocalCompanionStance==EMoonfallCompanionStance::Follow&&bFreshThreat)TryLocalCompanionStrike(Hero,Now)",mode)
        self.assertIn("FreshCompanionThreat(Now,CompanionThreatAt,Threat->Health",mode)
        self.assertIn("CompanionThreat.Reset();CompanionThreatAt=-1000.f",mode)

    def test_companion_recovery_preserves_saved_vitals_on_invalid_runtime_health(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        revive=mode.split("bool AMoonfallUnrealGameMode::ReviveLocalCompanion(",1)[1].split("void AMoonfallUnrealGameMode::PulseFollower(",1)[0]
        for guard in ("Hero->Health<=0.f","LocalCompanion->IsActorBeingDestroyed()",
                      "LocalCompanion->GetWorld()!=GetWorld()","!FMath::IsFinite(LocalCompanion->CompanionHealth)",
                      "LocalCompanion->CompanionHealth!=0.f","Next.ResidentId!=Scout->ResidentId"):
            self.assertLess(revive.index(guard),revive.index("Hero->CommitCompanionParty(Next)"))
        self.assertLess(revive.index("Hero->CommitCompanionParty(Next)"),revive.index("Scout->CompanionHealth=50.f"))
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseFollower(",1)[1]
        invalid=pulse.split("// Invalid runtime vitals must never be normalized into a saved defeat.",1)[1].split("if(Scout->CompanionHealth==0.f)",1)[0]
        for guard in ("!FMath::IsFinite(Scout->CompanionHealth)","Scout->CompanionHealth<0.f","Scout->CompanionHealth>100.f","return;"):
            self.assertIn(guard,invalid)
        self.assertNotIn("SyncCompanionVitals",invalid)
        self.assertNotIn("Scout->CompanionHealth=",invalid)

    def test_companion_cover_and_vitals_reject_corrupt_actor_state(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        cover=mode.split("float AMoonfallUnrealGameMode::ConsumeLocalCompanionCover(",1)[1].split("bool AMoonfallUnrealGameMode::CanReceiveCompanionAttack(",1)[0]
        sync=mode.split("void AMoonfallUnrealGameMode::SyncCompanionVitals(",1)[1].split("float AMoonfallUnrealGameMode::ConsumeLocalCompanionCover(",1)[0]
        for guard in ("Scout->GetWorld()!=GetWorld()", "!FMath::IsFinite(Scout->CompanionHealth)",
                      "Scout->CompanionHealth<=0.f", "Scout->CompanionHealth>100.f",
                      "!FMath::IsFinite(Damage)", "Damage<=0.f", "Hero->Health<=0.f"):
            self.assertLess(cover.index(guard),cover.index("LineTraceSingleByChannel"))
        for guard in ("!LocalCompanion->IsActorBeingDestroyed()", "LocalCompanion->GetWorld()==GetWorld()",
                      "FMath::IsFinite(LocalCompanion->CompanionHealth)",
                      "LocalCompanion->CompanionHealth>=0.f", "LocalCompanion->CompanionHealth<=100.f"):
            self.assertLess(sync.index(guard),sync.index("Hero->UpdateCompanionVitals("))

    def test_v27_companion_counterattack_is_committed_and_has_no_hero_fallback(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        self.assertIn("LockedCompanionTarget=Target;bCompanionAttackCommitted=true",enemy)
        self.assertIn("RecentCompanionAttacker.Get()==Scout",enemy)
        self.assertIn("Now-RecentCompanionAttackerAt<=8.f",enemy)
        commit=enemy.split("if(bCompanionAttackCommitted){",1)[1].split("if (bBoss)",1)[0]
        self.assertIn("LockedCompanionTarget.Get();LockedCompanionTarget.Reset()",commit)
        self.assertIn("Mode->ResolveCompanionCounterAttack",commit)
        self.assertIn("return;",commit)
        self.assertNotIn("Hero->ApplyMoonfallDamage",commit)
        receive=mode.split("void AMoonfallUnrealGameMode::ResolveCompanionCounterAttack(",1)[1].split(
            "float AMoonfallUnrealGameMode::GetCompanionAbilityRemaining(",1)[0]
        for guard in ("CanReceiveCompanionAttack(Hero,Target)","Enemy->bBoss||Enemy->bElite",
                      "CanCompanionCounter","LineTraceSingleByChannel","FollowerIncomingDamage",
                      "Target->CompanionHealth-Actual","Target->bCompanionDowned=true"):
            self.assertIn(guard,receive)
        for guard in ("!HasAuthority()", "!GetWorld()", "!FMath::IsFinite(Hero->Health)",
                      "Enemy->IsActorBeingDestroyed()", "!Enemy->HasLiveEncounterParent()",
                      "!FMath::IsFinite(Enemy->Health)", "Direction.IsNearlyZero()"):
            self.assertLess(receive.index(guard), receive.index("LineTraceSingleByChannel"))
        self.assertIn("Enemy->RememberCompanionAttacker(Scout,Now)",mode)
        self.assertIn("CanCompanionCounter",policy)
        eligibility=mode.split("bool AMoonfallUnrealGameMode::CanReceiveCompanionAttack(",1)[1].split("\n}",1)[0]
        for modal in ("bInventoryOpen","bOptionsOpen","bAtlasOpen","bTalentWebOpen","bCharacterStatsOpen","bSpellBookOpen","bResidentContextOpen"):
            self.assertNotIn(modal,eligibility)
        for guard in ("IsLocalCompanionOwner(Hero)","!Scout->bCompanionDowned","FMath::IsFinite(Scout->CompanionHealth)","Hero->Health>0.f"):
            self.assertIn(guard,eligibility)

    def test_companion_stance_and_move_validate_persisted_identity(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        stance=mode.split("bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[1].split("bool AMoonfallUnrealGameMode::SetLocalCompanionRole(",1)[0]
        move=mode.split("bool AMoonfallUnrealGameMode::OrderCompanionMove(",1)[1].split("bool AMoonfallUnrealGameMode::ReviveLocalCompanion(",1)[0]
        for scope in (stance,move):
            for guard in ("LocalCompanion->IsActorBeingDestroyed()", "LocalCompanion->GetWorld()!=GetWorld()",
                          "Next.ResidentId.IsNone()", "Next.ResidentId!=LocalCompanion->ResidentId"):
                self.assertLess(scope.index(guard),scope.index("Hero->CommitCompanionParty(Next)"))
        for guard in ("!FMath::IsFinite(LocalCompanion->CompanionHealth)", "LocalCompanion->CompanionHealth<=0.f", "LocalCompanion->CompanionHealth>100.f"):
            self.assertLess(move.index(guard),move.index("Hero->CommitCompanionParty(Next)"))
        self.assertLess(stance.index("Hero->CommitCompanionParty(Next)"),stance.index("LocalCompanionStance=Stance"))
        self.assertLess(move.index("Hero->CommitCompanionParty(Next)"),move.index("OrderedFollowerDestination=Destination"))

    def test_companion_support_revalidates_party_after_damage_callbacks(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split("bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        after=strike.split("if(!Enemy->TryCompanionSupportStrike(StrikeDamage))return;",1)[1]
        for guard in ("IsLocalCompanionOwner(Hero)", "LocalCompanion.Get()==Scout",
                      "!Scout->IsActorBeingDestroyed()", "Scout->GetWorld()==GetWorld()",
                      "FMath::IsFinite(Scout->CompanionHealth)"):
            self.assertLess(after.index(guard),after.index("if(!IsCurrentScout())return;"))
        self.assertLess(after.index("if(!IsCurrentScout())return;"),after.index("CompanionAbilityEndsAt=-1000.f"))
        self.assertLess(after.index("Enemy->HasLiveEncounterParent()"),after.index("Enemy->ApplyPostureDamage("))
        self.assertLess(after.index("Enemy->ApplyPostureDamage("),after.index("if(IsCurrentScout())Scout->OnCompanionSupportStrike();"))

    def test_companion_threat_and_support_reject_invalid_follower(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        report=mode.split("void AMoonfallUnrealGameMode::ReportCompanionThreat(",1)[1].split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[0]
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split("bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseFollower(",1)[1]
        for scope,actor,boundary in ((report,"LocalCompanion","CanReportCompanionThreat("),(strike,"Scout","CanCompanionStrike(")):
            for guard in (actor+"->IsActorBeingDestroyed()",actor+"->GetWorld()!=GetWorld()",
                          "!FMath::IsFinite("+actor+"->CompanionHealth)",actor+"->CompanionHealth<=0.f",
                          actor+"->CompanionHealth>100.f"):
                self.assertLess(scope.index(guard),scope.index(boundary))
        self.assertLess(pulse.index("Scout->IsActorBeingDestroyed()||Scout->GetWorld()!=GetWorld()"),pulse.index("SyncCompanionVitals(Hero)"))

    def test_companion_targeting_excludes_orphaned_encounter_minions(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        report=mode.split("void AMoonfallUnrealGameMode::ReportCompanionThreat(",1)[1].split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[0]
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split("bool AMoonfallUnrealGameMode::SetLocalCompanionStance(",1)[0]
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseFollower(",1)[1]
        self.assertLess(report.index("!Enemy->HasLiveEncounterParent()"),report.index("CanReportCompanionThreat("))
        self.assertLess(report.index("Existing->HasLiveEncounterParent()"),report.index("FreshCompanionThreat("))
        self.assertLess(strike.index("!Enemy->HasLiveEncounterParent()"),strike.index("CanCompanionStrike("))
        self.assertLess(pulse.index("!Threat->HasLiveEncounterParent()"),pulse.index("FreshCompanionThreat("))

    def test_companion_ability_rejects_invalid_actor_and_party_identity(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        ability=mode.split("bool AMoonfallUnrealGameMode::ActivateLocalCompanionAbility(",1)[1].split("void AMoonfallUnrealGameMode::ReportCompanionThreat(",1)[0]
        for guard in ("Scout->IsActorBeingDestroyed()", "Scout->GetWorld()!=GetWorld()",
                      "!FMath::IsFinite(Scout->CompanionHealth)", "Scout->CompanionHealth<=0.f",
                      "Scout->CompanionHealth>100.f"):
            self.assertLess(ability.index(guard),ability.index("CanActivateCompanionAbility("))
        for guard in ("Next.ResidentId.IsNone()", "Next.ResidentId!=Scout->ResidentId"):
            self.assertLess(ability.index(guard),ability.index("Next.AbilityReadyUtc="))
        self.assertLess(ability.index("Hero->CommitCompanionParty(Next)"),ability.index("CompanionAbilityReadyAt=Now+Cooldown"))

    def test_v27_companion_tactics_and_active_abilities(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        ability=mode.split("bool AMoonfallUnrealGameMode::ActivateLocalCompanionAbility(",1)[1].split(
            "void AMoonfallUnrealGameMode::ReportCompanionThreat(",1)[0]
        for guard in ("IsLocalCompanionOwner(Hero)","Scout->bCompanionDowned","Scout->CanHeroInteract(Hero)",
                      "CanActivateCompanionAbility","CompanionAbilityCooldown","GetCompanionGearTier(Scout->ResidentId,2)"):
            self.assertIn(guard,ability)
        self.assertIn("Scout->CompanionHealth+25.f",ability)
        self.assertIn("Now+(Role==1?6.f:8.f)",ability)
        self.assertIn("bPrecisionBurst?8.f:0.f",mode)
        self.assertIn("if(bPrecisionBurst&&CompanionAbilityRole==LocalCompanionRole&&LocalCompanionRole==EMoonfallCompanionRole::Striker)\n  CompanionAbilityEndsAt=-1000.f",mode)
        self.assertIn("SelectCompanionTactic",mode)
        for label in ("Intercepting","Flanking","Withdrawing"):
            self.assertIn('TEXT("'+label+'")',mode)
        for label in ("Second Wind","Brace","Precision Burst"):
            self.assertNotIn('TEXT("'+label+'")',hud)
        self.assertNotIn("Mode->ActivateLocalCompanionAbility(this)",hero)
        self.assertNotIn("GetCompanionAbilityRemaining()",hud)
        self.assertIn("CompanionAbilityCooldown",policy)

    def test_companion_commands_reject_invalid_hero_before_save(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        for method in ("CommitCompanionParty", "CommitCompanionProfile"):
            body=hero.split("bool AMoonfallHeroPawn::"+method+"(",1)[1].split("\n}",1)[0]
            before_save=body.split("SaveWorldProgress()",1)[0]
            for guard in ("HasAuthority()", "IsActorBeingDestroyed()", "!FMath::IsFinite(Health)", "Health<=0.f"):
                self.assertIn(guard,before_save)
        owner=mode.split("bool AMoonfallUnrealGameMode::IsLocalCompanionOwner(",1)[1].split("\n}",1)[0]
        self.assertIn("!Hero->IsActorBeingDestroyed()",owner)
        self.assertIn("FMath::IsFinite(Hero->Health)",owner)
        dismiss=mode.split("bool AMoonfallUnrealGameMode::DismissLocalCompanion(",1)[1].split("\n}",1)[0]
        self.assertLess(dismiss.index("Hero->CommitCompanionParty(Next)"),dismiss.index("LocalCompanion.Reset()"))

    def test_legacy_party_is_validated_but_not_restored(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("FMoonfallCompanionPartyRecord CompanionParty",save)
        self.assertIn("ValidCompanionParty(!Party.ResidentId.IsNone()",hero)
        self.assertIn("CompanionParty=FMoonfallCompanionPartyRecord{};",hero)
        self.assertNotIn("CompanionParty=Save->Version>=16",hero)
        restore=mode.split("void AMoonfallUnrealGameMode::TryRestoreCompanionParty(",1)[1].split("\n}",1)[0]
        self.assertNotIn("AttachCompanionParty(",restore)
        self.assertNotIn("SpawnActor",restore)

    def test_v27_follower_catchup_requires_safe_ground_and_sustained_separation(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        social=(SRC/"MoonfallNpcSocialSessionSubsystem.cpp").read_text()
        recovery=npc.split("bool AMoonfallWorldNPC::TrySafeFollowerCatchup(",1)[1].split(
            "void AMoonfallWorldNPC::WitnessNearbyDanger(",1)[0]
        for guard in ("HasAuthority()","bCompanionDowned","IsMovingOnGround()",
                      "IsRecentlyInCombatForAmbientAI()","ProjectPointToNavigation",
                      "Ground.ImpactNormal.Z<0.7","OverlapAnyTestByObjectType",
                      "LineTraceSingleByChannel(Sight","TeleportTo(Destination",
                      "bFollowerWaypointValid=false"):
            self.assertIn(guard,recovery)
        self.assertLess(recovery.index("OverlapAnyTestByObjectType"),recovery.index("TeleportTo(Destination"))
        self.assertIn("LocalCompanionStance==EMoonfallCompanionStance::Follow&&!bFollowerMoveOrdered",mode)
        self.assertIn("if(!bRecoverySafe)FollowerSeparatedAt=-1.f",mode)
        self.assertIn("CanRecoverFollower(Separation,Now-FollowerSeparatedAt,true)",mode)
        self.assertIn("NextFollowerCatchupAt=Now+5.f",mode)
        self.assertIn("distanceSquared>=1800.0*1800.0",policy)
        self.assertIn("separatedSeconds>=8.0",policy)
        self.assertIn("std::numeric_limits<int64>::max()",social)

    def test_v27_companion_gear_and_recovery_regressions(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        trade=hero.split("bool AMoonfallHeroPawn::TradeCompanionGear(",1)[1].split(
            "bool AMoonfallHeroPawn::CommitCompanionParty(",1)[0]
        self.assertIn("BestScore=GetItemPower(Old)",trade)
        self.assertIn("Score=GetItemPower(Code)",trade)
        self.assertIn("if(Score>BestScore)",trade)
        self.assertIn("Worn[I]=GetRawEquipmentSlotCode(I)",trade)
        self.assertIn("CanRemoveFullCopy(Code,Worn,",trade)
        self.assertIn("ProtectedCodes.Contains(Code)",trade)
        self.assertLess(trade.index("CanRemoveFullCopy"),trade.index("InventoryItemCodes.RemoveAt(Index)"))
        self.assertIn("if(!bFreshThreat&&!Hero->IsRecentlyInCombatForAmbientAI())",mode)
        self.assertIn("||Hero->bResidentContextOpen){FollowerSeparatedAt=-1.f;return;}",mode)
        self.assertIn("!FMath::IsFinite(Scout->CompanionHealth)",mode)
        self.assertIn("&& !bFreshThreat".replace(" ",""),mode.replace(" ",""))
        self.assertIn("Distance<=StopDistance&&bSameFloor",npc)
        self.assertIn("FMath::Abs(Final.Z-Goal.Z)<=150.0",npc)
        self.assertIn("!Final.ContainsNaN()&&FVector::Dist2D(Final,Goal)<=StopDistance",npc)
        self.assertIn("FMath::Max(0.0,Distance-StopDistance)",npc)

    def test_v27_guard_reports_remain_indirect_and_contextual(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        subsystem=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        report=subsystem.split("bool UMoonfallLivingWorldSubsystem::GetNearbyCombatReport(",1)[1].split(
            "bool UMoonfallLivingWorldSubsystem::ReportWitnessToGuard(",1)[0]
        for condition in ("R.bCrime","R.bDirectWitness","R.bWitnessReport","R.Hops<1","R.Hops>3",
                          "R.ExpiresAt-Time","NearbyCombat_","FVector::DistSquared(Location,R.Location)",
                          "MoonfallGuardReports::Valid(Candidate,false)","MoonfallGuardReports::Prefer(Candidate,Best,false)"):
            self.assertIn(condition,report)
        policy=(SRC/"MoonfallGuardReportPolicy.h").read_text()
        for condition in ("C.Confidence>=40&&C.Confidence<=75","C.Remaining>0.0","WatchRadius=1800.0",
                          "C.DistanceSq<=WatchRadius*WatchRadius","A.Confidence>B.Confidence"):
            self.assertIn(condition,policy)
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("bReviewingCombatReport=false;",movement)
        self.assertIn("bGuard && !bInConversation",movement)
        self.assertIn("bReviewingCombatReport=Society->GetNearbyCombatReport",movement)
        self.assertIn('TEXT("Reviewing Reports")',movement)
        self.assertNotIn("WitnessNearbyDanger(",movement)
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1].split(
            "bool AMoonfallWorldNPC::OfferResidentQuest(",1)[0]
        self.assertIn("Nothing is confirmed yet.",talk)
        self.assertIn("I cannot say for certain.",talk)
        self.assertLess(talk.index("Now-LastDangerAt<85.f"),talk.index("GetNearbyCombatReport"))
        self.assertNotIn("ChangeResidentBond(",talk)
        self.assertNotIn("ReportWitnessToGuard(",talk)

    def test_v27_guard_watch_points_stay_inside_authored_patrol(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        move=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split(
            "int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertLess(move.index("PauseResidentMotion("),move.index("GuardWatchPoint("))
        self.assertIn("!bSheltering && !bInConversation && !bHoldCompanion && !bNearHero",move)
        self.assertIn("!MoonfallLivingSimulation::Severe(Weather)",move)
        self.assertIn("GuardReport.Location-AuthoredHomeLocation",move)
        self.assertIn("GuardReport.Confidence,bReviewingCombatReport",move)
        for point in ("Side=-65.f; Front=0.f","Side=65.f; Front=0.f",
                      "Side=0.f; Front=45.f","Side=0.f; Front=-45.f"):
            self.assertIn(point,move)
        self.assertIn("AuthoredHomeLocation+FVector(Side,Front,0.f)",move)
        self.assertIn("Step.GetClampedToMaxSize2D(RoutineStep)",move)
        self.assertNotIn("MoveToLocation(",move)
        self.assertNotIn("SetActorLocation(",move)

    def test_resident_behavior_uses_weather_with_no_personal_tick(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("PrimaryActorTick.bCanEverTick = false;",npc)
        self.assertIn("AdvanceLivingRoutine(float Now,",npc)
        self.assertIn("Step.GetClampedToMaxSize2D(RoutineStep)",npc)
        self.assertIn("MoonfallLivingSimulation::ActivityFor(Role,Shift,Weather)",npc)
        self.assertIn("Now-LastDangerAt<85.f",npc)
        self.assertIn("if (bAmbientVisitor) return 0;",npc)
        self.assertIn("if (bAmbientVisitor || ResidentId.IsNone()",npc)
        self.assertIn("IsRecentlyInCombatForAmbientAI() const",hero)
        self.assertNotIn("GetAllActorsOfClass(",npc)

    def test_global_celestial_lighting_only_modifies_explicit_unique_sun(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        global_light=arena.split("void AMoonfallArena::UpdateCelestialGlobalLighting(",1)[1].split("\n}",1)[0]
        self.assertIn('ActorHasTag(FName(TEXT("MoonfallCelestial")))',global_light)
        self.assertIn("TaggedCount==1&&IsValid(Selected)",global_light)
        self.assertIn("EComponentMobility::Movable",global_light)
        self.assertNotIn("NewObject",global_light)
        self.assertNotIn("SetLightColor",global_light)
        self.assertLess(global_light.index("if(LastGlobalLightBucket==Bucket)return;"),global_light.index("Light->SetIntensity("))
        self.assertIn("LivingArena->UpdateCelestialGlobalLighting(CelestialNow);",mode)
        end=arena.split("void AMoonfallArena::EndPlay(",1)[1].split("\n}",1)[0]
        self.assertIn("Light->SetIntensity(CelestialBaseIntensity);",end)

    def test_celestial_wait_is_explicit_safe_and_transactional(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        wait=hero.split("bool AMoonfallHeroPawn::TryWaitCelestialHours(int32 Hours)",1)[1].split("\n}",1)[0]
        for guard in ("NM_Standalone","GetPlayerPawn(this,0)!=this","bWorldProgressSaveInProgress","IsRecentlyInCombatForAmbientAI()","IsMovingOnGround()","IsNearStartingSanctuary()","TActorIterator<AMoonfallEnemy>"):
            self.assertLess(wait.index(guard),wait.index("CelestialSavedPhase=MoonfallLivingSimulation::WaitCelestialClock"))
        self.assertLess(wait.index("if(!SaveWorldProgress())"),wait.index("CelestialSavedPhase=PreviousPhase;"))
        self.assertIn("CelestialSessionAnchor=PreviousAnchor;",wait)
        self.assertNotIn("SetGlobalTimeDilation",wait)

    def test_celestial_checkpoint_validation_and_respawn_no_rewind(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        writer=hero.split("bool AMoonfallHeroPawn::SaveWorldProgress()",1)[1].split("\n}",1)[0]
        reader=hero.split("bool AMoonfallHeroPawn::LoadWorldProgress()",1)[1].split("\n}",1)[0]
        self.assertIn("double CelestialClockSeconds = -1.0;",save)
        self.assertLess(writer.index("ValidCelestialSave(CelestialSavedPhase)"),writer.index("Save->CelestialClockSeconds=GetCelestialClockSeconds();"))
        self.assertLess(reader.index("ValidCelestialSave(Save->CelestialClockSeconds)"),reader.index("bWorldProgressLoadInProgress = true;"))
        self.assertLess(reader.index("TeleportTo(SavedCheckpoint"),reader.index("CelestialSavedPhase=Save->CelestialClockSeconds"))
        self.assertIn("if(!bWorldProgressInitialized){\n  CelestialSavedPhase=",reader)

    def test_regional_geometry_reserves_instances_and_weather_keeps_zone_identity(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        region=arena.split("void AMoonfallArena::CreateRegionalLandmarks()",1)[1].split(
            "void AMoonfallArena::UpdateRegionWeather(",1)[0]
        self.assertLess(region.index("Details->PreAllocateInstancesMemory("),
                        region.index("Details->AddInstance("))
        self.assertLess(region.index("RegionWeatherLights.SetNum(6);"),
                        region.index("RegionWeatherLights[Zone]=Light;"))
        self.assertNotIn("RegionWeatherLights.Add(Light)",region)
        weather=arena.split("void AMoonfallArena::UpdateRegionWeather(",1)[1].split(
            "void AMoonfallArena::BeginPlay()",1)[0]
        self.assertIn("RegionWeatherLights[Zone]",weather)
        self.assertIn("if (!IsValid(Light)) continue;",weather)
        self.assertIn("WeatherFor(Zone,Phase)",weather)
        self.assertIn("LastRegionWeatherPhase=-1;", region)
        self.assertIn("for (int32& WeatherId : AppliedRegionWeather) WeatherId=INDEX_NONE;", region)
        self.assertIn("LastRegionalCelestialHour=-1;", region)
        self.assertIn("const bool bHourChanged=LastRegionalCelestialHour!=Hour;",weather)
        self.assertIn("AppliedLunarTintWeight[Zone]!=LunarWeight",weather)
        self.assertLess(weather.index("if (!bTintChanged && !bHourChanged) continue;"),
                        weather.index("Light->SetLightColor(FMath::Lerp("))
        self.assertLess(weather.index("LunarWeatherTintWeight(Corruption,Weather)"),weather.index("if (!bTintChanged && !bHourChanged) continue;"))
        self.assertLess(weather.index("Light->SetIntensity(Intensity*MoonfallLivingSimulation::RegionalCelestialLightScale(Hour));"),
                        weather.index("AppliedRegionWeather[Zone]=WeatherId;"))
        self.assertIn("const int32 WeatherId=static_cast<int32>(Weather);", weather)
        self.assertLess(arena.index("DungeonRoad->PreAllocateInstancesMemory(30);"),
                        arena.index("DungeonRoad->AddInstance("))

    def test_regional_landmarks_and_weather_hud_are_budgeted(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        header=(SRC/"MoonfallArena.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        landscape=arena.split("void AMoonfallArena::CreateRegionalLandmarks()",1)[1].split(
            "void AMoonfallArena::BeginPlay()",1)[0]
        self.assertIn("Zone<6",landscape)
        self.assertIn("RegionLandmarkDetails=Details;",landscape)
        self.assertIn("Details->SetCollisionEnabled(ECollisionEnabled::NoCollision);",landscape)
        self.assertIn("Details->SetCullDistances(18000,28000);",landscape)
        self.assertIn("Light->SetCastShadows(false);",landscape)
        self.assertIn("Light->SetAttenuationRadius(3000.f);",landscape)
        self.assertIn("LastRegionWeatherPhase=Phase;",landscape)
        self.assertIn("if (!bTintChanged && !bHourChanged) continue;",landscape)
        self.assertIn("MoonfallLivingSimulation::WeatherFor(Zone,Phase)",landscape)
        self.assertIn("bEnableRegionalLandmarks = true;",header)
        self.assertIn("CreateRegionalLandmarks();",arena)
        quest=hud.split("// World-wide quest tracker,",1)[1].split(
            "// Compact circular resource HUD",1)[0]
        self.assertIn("MoonfallLivingSimulation::WeatherName(Climate)",quest)
        self.assertIn("CelestialMinute(Hero->GetCelestialClockSeconds())",quest)
        self.assertIn('TEXT("%02d:%02d | %s")',quest)
        self.assertIn("ClockMinute/60,ClockMinute%60",quest)
        self.assertNotIn("TActorIterator",quest)
        self.assertNotIn("GetAllActorsOfClass",quest)

    def test_bounded_round_robin_residents_do_not_starve(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("constexpr int ResidentBudget=20;",policy)
        self.assertIn("constexpr int ResidentRegistryBudget=80;",policy)
        self.assertIn("ResidentWindowIndex(int cursor,int step,int registered)",policy)
        self.assertIn("int32 NextResidentPulseIndex = 0;",header)
        self.assertIn("ProcessNearbyResidents(",pulse)
        self.assertIn("PulseResidents.Append(LivingResidents);",pulse)
        self.assertIn("NextResidentPulseIndex,ResidentCountAtStart,",pulse)
        self.assertIn("LocalCombatAwareness(DistSq,ResidentPosition.Z-HeroLocation.Z)",pulse)
        self.assertIn("if(!LiveResidentPulse()||!LiveResident(NPC))return;",pulse)
        self.assertLess(pulse.index("if(!LiveResidentPulse())return;",pulse.index("Bond,bGuide,bHold,ResidentCelestialSeconds);")),pulse.index("ResolveGuardConfrontation(Hero,ConfrontedGuard.Get())"))
        self.assertNotIn("NextResidentPulseIndex,LivingResidents.Num()",pulse)
        self.assertIn("ResidentCountAtStart=PulseResidents.Num()",pulse)
        self.assertIn("DistSq<=FMath::Square(1600.f)",pulse)
        self.assertIn("NPC->WitnessNearbyDanger(Now);",pulse)
        self.assertIn("NPC->AdvanceLivingRoutine(Now,HeroLocation,",pulse)
        self.assertIn("Hero->bResidentContextOpen && Hero->FocusedResident.Get()==NPC",pulse)
        self.assertIn("while(inspected<registered && processed<ResidentBudget)",policy)
        self.assertIn("if(!isNearby(index))continue;",policy)
        self.assertIn("return ResidentWindowIndex(start,inspected,registered);",policy)
        self.assertIn("static_cast<long long>(cursor)+step",policy)
        self.assertIn("ResidentWindowIndex(std::numeric_limits<int>::max(),1,80)==48",policy)
        self.assertNotIn("for (int32 Step=0;Step<ResidentSlice;++Step)",pulse)
        self.assertIn("LivingResidents.Num() >= MoonfallLivingSimulation::ResidentRegistryBudget",mode)
        self.assertIn("Scanned<MoonfallLivingSimulation::ResidentRegistryBudget",pulse)
        self.assertNotIn("GetAllActorsOfClass(",pulse)

    def test_controller_npc_interaction_search_reaches_late_spawned_residents(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        search=hero.split("AMoonfallWorldNPC* AMoonfallHeroPawn::GetNearestResidentNPC() const {",1)[1].split(
            "void AMoonfallHeroPawn::CloseResidentContext()",1)[0]
        # The old first-64 cap made some of the 80 registered residents,
        # plus transient roadside visitors, impossible to select by controller.
        self.assertIn("for (TActorIterator<AMoonfallWorldNPC> It(GetWorld()); It; ++It)",search)
        self.assertNotIn("Checked < 64",search)
        self.assertNotIn("Checked <",search)
        self.assertIn("Candidate->CanHeroInteract(this)",search)
        self.assertIn("DistSq < BestDistSq",search)
        self.assertIn("constexpr int ResidentRegistryBudget=80;",policy)
        self.assertIn("Visitor->bAmbientVisitor=true;",mode)
        # Nearest-NPC lookups are input-triggered, never performed per frame.
        self.assertIn("AMoonfallWorldNPC* Resident = GetNearestResidentNPC();",
                      hero.split("void AMoonfallHeroPawn::OpenFocusedResidentContext()",1)[1])
        self.assertNotIn("GetNearestResidentNPC()",mode)

    def test_runtime_residents_register_without_permanent_actor_rescans(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        npc_h=(SRC/"MoonfallWorldNPC.h").read_text()
        self.assertIn("void RegisterLivingResident(AMoonfallWorldNPC* Resident);",header)
        self.assertIn("void UnregisterLivingResident(AMoonfallWorldNPC* Resident);",header)
        self.assertIn("void AMoonfallUnrealGameMode::RegisterLivingResident(",mode)
        self.assertIn("LivingResidents.ContainsByPredicate(",mode)
        self.assertIn("LivingResidents.Num() >= MoonfallLivingSimulation::ResidentRegistryBudget",mode)
        self.assertIn("LivingResidents.RemoveAll(",mode)
        self.assertIn("RegisterLivingResident(*It);",mode)
        self.assertIn("Mode->RegisterLivingResident(this);",npc)
        self.assertIn("Mode->UnregisterLivingResident(this);",npc)
        self.assertIn("virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;",npc_h)
        # The event visitor must be flagged before BeginPlay registration
        # can run, and must never be retained as a permanent resident.
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("SpawnActorDeferred<AMoonfallWorldNPC>",pulse)
        self.assertIn("Visitor->bAmbientVisitor=true;",pulse)
        self.assertIn("Visitor->FinishSpawning(SpawnTransform);",pulse)
        self.assertLess(pulse.index("Visitor->bAmbientVisitor=true;"),
                        pulse.index("Visitor->FinishSpawning(SpawnTransform);"))
        self.assertIn("if (!IsValid(Spawned)||Spawned->IsActorBeingDestroyed())",pulse)
        self.assertLess(pulse.index("if (!IsValid(Spawned)||Spawned->IsActorBeingDestroyed())"),pulse.index("ActiveAmbientEncounter=Spawned;"))
        self.assertIn("if (!bAmbientVisitor)",npc)
        self.assertIn("if (!IsValid(Resident) || Resident->IsActorBeingDestroyed()",mode)
        self.assertNotIn("GetAllActorsOfClass(",mode)

    def test_six_regions_have_distinct_road_encounter_dialogue(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        rumor=mode.split("static const TCHAR* const RegionRumors[6] = {",1)[1].split("};",1)[0]
        for region in ("Ashen Wilds","Moonveil Forest","Hollow Depths",
                       "Iron Foundry","Frostbound Reach","Eclipse Wastes"):
            self.assertIn(region,rumor)
        self.assertEqual(rumor.count("TEXT("),6)
        self.assertIn("Visitor->Greeting=FText::FromString(Story);",mode)
        self.assertIn("MoonfallLivingSimulation::Severe(CurrentWeather)",mode)
        self.assertIn("if (Region>=0 && Region<6)",mode)
        self.assertNotIn("SaveWorldProgress",rumor)

    def test_cached_road_event_is_visible_without_scanning_or_blocking_quests(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        hint=mode.split("FString AMoonfallUnrealGameMode::GetNearbyAmbientEventHint(",1)[1].split(
            "void AMoonfallUnrealGameMode::BeginPlay()",1)[0]
        self.assertIn("ActiveAmbientEncounter.Get()",hint)
        self.assertIn("FMath::Square(1250.f)",hint)
        self.assertIn("Visitor->bAmbientVisitor",hint)
        self.assertIn("ROAD EVENT: %s | APPROACH TO TALK",hint)
        self.assertIn("ROAD EVENT: HOSTILE CREATURE | DODGE OR LEAVE",hint)
        self.assertNotIn("TActorIterator",hint)
        self.assertNotIn("GetAllActorsOfClass",hint)
        self.assertIn("FString GetNearbyAmbientEventHint(",header)
        tracker=hud.split("// World-wide quest tracker,",1)[1].split(
            "// Compact circular resource HUD",1)[0]
        self.assertIn("GetNearbyAmbientEventHint(Hero->GetActorLocation())",tracker)
        self.assertIn("if (!EventHint.IsEmpty()) Context=EventHint;",tracker)
        self.assertIn("if (!bSanctuaryObjective && GetWorld())",tracker)
        self.assertIn('Context = TEXT("OPTIONAL: Exit via the south gate whenever ready");',tracker)
        self.assertIn("HudText(Objective,",tracker)
        self.assertNotIn("TActorIterator",tracker)

    def test_ambient_spawn_gate_includes_every_modal_without_freezing_existing_events(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        gate=pulse.split("const bool bModal=",1)[1].split("if (!MoonfallLivingSimulation::MayEncounter(",1)[0]
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        modal_gate=hero.split("bool AMoonfallHeroPawn::IsRoadPresentationBlocked() const",1)[1].split("\n}",1)[0]
        self.assertIn("Hero->IsRoadPresentationBlocked()",gate)
        for modal in ("bInventoryOpen","bOptionsOpen","bAtlasOpen","bCharacterStatsOpen",
                      "bSpellBookOpen","bResidentContextOpen","bTalentWebOpen",
                      "bWaterSwimming","bCelestialWaitOpen","bCelestialWaitInProgress",
                      "bRespawnInProgress","bWorldProgressLoadInProgress"):
            self.assertIn(modal,modal_gate)
        self.assertIn("FocusedResident.IsValid()",modal_gate)
        self.assertIn("bCombatNearby",gate)
        self.assertLess(pulse.index("ShouldRetireAmbient("),pulse.index("const bool bModal="))
        self.assertLess(pulse.index("MayEncounter("),pulse.index("World->LineTraceSingleByChannel("))

    def test_one_global_pulse_and_bounded_roadside_encounters(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        self.assertIn("PulseLivingWorld()",mode)
        self.assertIn("&AMoonfallUnrealGameMode::PulseLivingWorld, 4.f, true, 4.f",mode)
        self.assertIn("if (!bLivingResidentCacheInitialized)",mode)
        self.assertIn("Scanned<MoonfallLivingSimulation::ResidentRegistryBudget",mode)
        self.assertIn("RegisterLivingResident(*It);",mode)
        self.assertIn("NPC->AdvanceLivingRoutine(Now,HeroLocation,",mode)
        self.assertIn("NPC->WitnessNearbyDanger(Now);",mode)
        self.assertIn("LivingArena->UpdateRegionWeather(Now,CelestialNow,",mode)
        self.assertLess(mode.index("bRegionalDangerReady=bCampaignReady;"),mode.index("LivingArena->UpdateRegionWeather(Now,CelestialNow,"))
        self.assertIn("MoonfallLivingSimulation::MayEncounter(",mode)
        self.assertIn("Hero->IsNearStartingSanctuary()",mode)
        self.assertIn("HeroLocation.Y > -1800.f",mode)
        self.assertIn("World->LineTraceSingleByChannel(",mode)
        self.assertIn("ActiveAmbientEncounter=Spawned;",mode)
        self.assertIn("NextAmbientEncounterAt=Now+150.f;",mode)
        self.assertIn("Spawned->SetLifeSpan(0.f);",mode)
        self.assertIn("ActiveAmbientExpiresAt=Now+100.f;",mode)
        self.assertIn("MoonfallAmbientEncounter",mode)
        self.assertIn("bAmbientVisitor=true;",mode)
        self.assertIn("FTimerHandle LivingWorldPulseTimer",header)
        self.assertIn("TWeakObjectPtr<AMoonfallWorldNPC>",header)
        self.assertIn("if (!bAmbientVisitor && Disposition",npc)
        self.assertNotIn("GetAllActorsOfClass(",mode)

    def test_dead_or_missing_pawn_still_retires_expired_events(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("const bool bHeroActive=IsValid(Hero) && Hero->IsPlayerControlled()",pulse)
        self.assertIn("Hero->Health>0.f;",pulse)
        self.assertIn("const bool bHeroReady=bHeroActive && !HeroLocation.ContainsNaN();",pulse)
        self.assertIn("const bool bTalkingToVisitor=bHeroReady && Hero->bResidentContextOpen",pulse)
        self.assertIn("const bool bNearbyMonsterBattle=bCombatNearby",pulse)
        self.assertIn("if (!IsValid(Active) || Active->IsActorBeingDestroyed())",pulse)
        self.assertIn("ActiveAmbientEncounter.Reset();",pulse)
        self.assertIn("ActiveAmbientExpiresAt=-1.f;",pulse)
        # Expiry happens before the invalid player returns. Previous code
        # returned early and could leak the one active ambient event forever.
        self.assertLess(pulse.index("ShouldRetireAmbient("),
                        pulse.index("if (!bHeroReady) return;"))
        self.assertLess(pulse.index("if (!bHeroReady) return;"),
                        pulse.index("NPC->AdvanceLivingRoutine(Now,HeroLocation,"))
        self.assertNotIn("Spawned->SetLifeSpan(100.f);",pulse)

    def test_road_encounters_follow_travel_without_crossing_region_edges(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        self.assertIn("RoadEncounterOffset(float worldX,float travelVelocityX)",policy)
        self.assertIn("RegionFromWorldX(worldX+preferred)==region",policy)
        self.assertIn("RegionFromWorldX(worldX-preferred)==region",policy)
        self.assertIn("if(region<0)return 0.f;",policy)
        self.assertIn("HeroLocation.X,Hero->GetVelocity().X",pulse)
        self.assertIn("if (CandidateOffset==0.f) return;",pulse)
        self.assertIn("HeroLocation.X+CandidateOffset,-2500.f",pulse)
        self.assertIn("RegionFromWorldX(Candidate.X)!=Region",pulse)
        self.assertEqual(pulse.count("World->LineTraceSingleByChannel("),1)
        self.assertNotIn("HeroLocation.X+600.f,-2500.f",pulse)

    def test_encounter_lifetime_preserves_live_conversations_and_battles(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        for name in ("ActiveAmbientEncounter.Get()",
                     "Hero->bResidentContextOpen",
                     "Hero->FocusedResident.Get()==Active",
                     'Active->ActorHasTag(FName(TEXT("MoonfallAmbientEncounter")))',
                     "bCombatNearby","FMath::Square(1200.f)",
                     "ShouldRetireAmbient(",
                     "Active->Destroy();",
                     "ActiveAmbientEncounter.Reset();",
                     "ActiveAmbientExpiresAt=-1.f;"):
            self.assertIn(name,pulse)
        self.assertLess(pulse.index("ShouldRetireAmbient("),pulse.index("if (Now<NextAmbientEncounterAt) return;"))
        retire_branch=pulse.split("if (MoonfallLivingSimulation::ShouldRetireAmbient(",1)[1].split(
            "if(!LocalCompanion.IsValid()",1)[0]
        self.assertLess(retire_branch.index("ResolveFailedSupplyRoute();"),
                        retire_branch.index("ActiveAmbientEncounter.Reset();"))
        self.assertLess(retire_branch.index("ActiveAmbientEncounter.Reset();"),
                        retire_branch.index("Active->Destroy();"))
        self.assertLess(retire_branch.index("ActiveAmbientExpiresAt=-1.f;"),
                        retire_branch.index("Active->Destroy();"))
        after_destroy=retire_branch.split("Active->Destroy();",1)[1]
        self.assertIn("||ActiveAmbientEncounter.IsValid())return;",after_destroy)
        self.assertIn("!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=World",after_destroy)
        self.assertIn("UGameplayStatics::GetPlayerPawn(this,0)!=Hero",after_destroy)
        self.assertNotIn("ActiveAmbientEncounter.Reset();",after_destroy)
        self.assertIn("float ActiveAmbientExpiresAt = -1.f;",header)
        self.assertIn("!conversationActive&&!monsterBattleActive",policy)
        self.assertIn("Spawned->SetLifeSpan(0.f);",pulse)
        self.assertNotIn("Spawned->SetLifeSpan(100.f);",pulse)
        self.assertIn("ActiveAmbientExpiresAt=Now+100.f;",pulse)

    def test_rumor_selection_reuses_live_listener_snapshot(self):
        source=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        selector=source.split("FName UMoonfallLivingWorldSubsystem::FindUsefulRumor(",1)[1].split("bool UMoonfallLivingWorldSubsystem::GetRelayedMoralNews(",1)[0]
        self.assertEqual(selector.count("Knowledge.Find(Listener)"),1)
        self.assertEqual(selector.count("Now()"),1)
        self.assertNotIn("GetRumor(Listener,",selector)
        self.assertLess(selector.index("Priority==BestPriority&&R.ExpiresAt>BestExpiry"),selector.index("const FMoonfallWorldRumor* Known=nullptr"))
        self.assertIn("Entry.RumorId==R.RumorId&&MoonfallRumorMemory::Live(Time,Entry.ExpiresAt)",selector)
        self.assertIn("Known->bDirectWitness||Known->bWitnessReport||Known->Confidence>=Confidence",selector)
        self.assertIn("!Known&&!CanAdmitNewAmbientNews(LiveCount,WeakestGossip,Confidence)",selector)

    def test_full_rumor_ledger_retries_at_earliest_possible_expiry(self):
        source=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        header=(SRC/"MoonfallLivingWorldSubsystem.h").read_text()
        self.assertIn("double RumorCapacityRetryAt=-1.0;",header)
        self.assertIn("Time>=RumorCapacityCheckedAt&&Time<RumorCapacityRetryAt",source)
        store=source.split("bool UMoonfallLivingWorldSubsystem::StoreRumor(",1)[1].split("bool UMoonfallLivingWorldSubsystem::PublishObservation",1)[0]
        self.assertLess(store.index("if(IsRumorCapacityBlocked(Time))return false;"),store.index("Knowledge.CreateIterator()"))
        self.assertIn("if(It.Value().IsEmpty())It.RemoveCurrent();",store)
        self.assertIn("if(NextExpiry==0.0||R.ExpiresAt<NextExpiry)NextExpiry=R.ExpiresAt;",store)
        self.assertIn("RumorCapacityRetryAt=NextExpiry;",store)
        self.assertIn("FMath::Min(RumorCapacityRetryAt,Rumor.ExpiresAt)",store)
        self.assertIn("if(!ListenerMemory&&IsRumorCapacityBlocked(Time))return NAME_None;",source)
        self.assertEqual(source.count("RumorCapacityCheckedAt=RumorCapacityRetryAt=-1.0;"),2)

    def test_severe_weather_guard_patrol_stays_within_post_budget(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        movement=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("eligible&&role==ERole::Guard&&Severe(weather)",policy)
        self.assertIn("patrol?offset*0.5f:offset",policy)
        self.assertIn("patrol&&step>16.f?16.f:step",policy)
        self.assertIn("bUsePersonalityRoutines&&!bInConversation&&!bHoldCompanion&&!bCompanionDowned&&!bSheltering&&!bHoldPost",movement)
        self.assertIn("WeatherGuardPatrol(Role,Weather,",movement)
        self.assertIn("WeatherGuardOffset(Side,bWeatherPatrol)",movement)
        self.assertIn("WeatherGuardOffset(Front,bWeatherPatrol)",movement)
        self.assertEqual(movement.count("(!MoonfallLivingSimulation::Severe(Weather)||bWeatherPatrol)"),2)
        self.assertIn("Direction.GetClampedToMaxSize2D(65.f)\n      *MoonfallLivingSimulation::WeatherGuardOffset(1.f,bWeatherPatrol)",movement)
        self.assertLess(movement.index("GuardReport.Confidence,bReviewingCombatReport)"),movement.index("WeatherGuardOffset(Side,bWeatherPatrol)"))
        self.assertLess(movement.index("if(bInvestigatingCrime&&!bHoldPost&&!bSheltering&&!bNearHero"),movement.index("WeatherGuardOffset(1.f,bWeatherPatrol)"))
        self.assertIn("WeatherGuardStep(MoonfallLivingSimulation::RegionalRoutineStepLimit(Regional),bWeatherPatrol)",movement)
        self.assertIn("Regional==RegionRoutine::Normal&&!bWeatherPatrol",movement)
        self.assertIn('bWeatherPatrol?TEXT("Weather Patrol")',movement)
        self.assertEqual(movement.count("LineTraceSingleByChannel("),3)

    def test_waystation_contract_catalog_matches_spawned_residents(self):
        import re
        arena=(SRC/"MoonfallArena.cpp").read_text()
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        sites=arena.split("static const FWaystationSite Sites[6] = {",1)[1].split(
            "RegionalWaystationFloors->ClearInstances()",1)[0]
        rows=re.findall(r'\{TEXT\("([^"]+)"\), TEXT\("(waystation_[a-z]+)"\), TEXT\("[^"]+"\),\s*TEXT\("(waystation_[a-z_]+)"\), TEXT\("([^"]+)"\),\s*TEXT\("(waystation_[a-z_]+)"\), TEXT\("([^"]+)"\),[\s\S]*?, (\d+), (\d+)\}',sites)
        self.assertEqual(len(rows),6)
        entries=re.findall(r'\{"(waystation_[a-z_]+)", "([^"]+)", "[^"]+", "([^"]+)", (\d+)\}',journal)
        self.assertEqual(len(entries),12)
        by_id={key:(name,location.upper(),int(race)) for key,name,location,race in entries}
        self.assertEqual(len(by_id),12)
        self.assertEqual(len({row[1] for row in rows}),6)
        for location,_,scout,scout_name,companion,companion_name,scout_race,companion_race in rows:
            self.assertEqual(by_id[scout],(scout_name,location,int(scout_race)))
            self.assertEqual(by_id[companion],(companion_name,location,int(companion_race)))
        self.assertIn("RegionalWaystationRuins->SetCanEverAffectNavigation(false)",arena)
        self.assertIn("FVector(ZoneCenterX, -1800.f, -20.f), FVector(7.4f, 9.6f, 0.4f)",arena)
        self.assertIn("FVector(X, -2500.f, -20.f), FVector(13.5f, 9.f, 0.4f)",arena)
        # The camp floor and road overlap by 230 units and share Z=0.
        self.assertEqual((-2050)-(-2280),230)
        # Camp centers are far from the central arena and dungeon chamber strip.
        for zone in range(6):
            center=(zone*5+2-14.5)*1350
            self.assertGreater(abs(center)-370,1500)

    def test_story_only_residents_cannot_offer_unsaveable_contracts(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hero_h=(SRC/"MoonfallHeroPawn.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("bool SupportsResidentContract(FName ResidentId) const;",hero_h)
        self.assertIn("return IsNamedMoonfallResident(ResidentId);",hero)
        # The resident allowlist includes both Firstlight sanctuary NPCs.
        validator=hero.split("bool IsNamedMoonfallResident(FName Id) {",1)[1].split(
            "bool AMoonfallHeroPawn::SupportsResidentContract(",1)[0]
        self.assertIn("return NamedMoonfallResidentIds().Contains(Id);",validator)
        catalog=(SRC/"MoonfallQuestJournal.h").read_text()
        for name in ("CrossroadsGuide","FirstlightArchivist","FirstlightWatchkeeper"):
            self.assertIn('{"'+name+'",',catalog)
        builder=hero.split("const TArray<FName>& NamedMoonfallResidentIds() {",1)[1].split(
            "bool IsNamedMoonfallResident(FName Id) {",1)[0]
        self.assertIn("for (const auto& Entry : MoonfallQuestJournal::Residents)",builder)
        self.assertIn("Result.Add(FName(UTF8_TO_TCHAR(Entry.Id)))",builder)
        # Do not present quest offers for unknown editor-spawned or dynamic NPCs.
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1].split(
            "bool AMoonfallWorldNPC::OfferResidentQuest(",1)[0]
        self.assertIn("Hero->SupportsResidentContract(ResidentId)",talk)
        self.assertLess(talk.index("Hero->SupportsResidentContract(ResidentId)"),
                        talk.index("I have a task for you. Select Accept"))
        choice=hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[1].split(
            "// Bounded, persistent faction relationship API.",1)[0]
        self.assertIn("if (Resident->bAmbientVisitor)",choice)
        self.assertIn("if (!SupportsResidentContract(Resident->ResidentId))",choice)
        self.assertIn("This resident has no contract.",choice)
        self.assertLess(choice.index("if (!SupportsResidentContract("),
                        choice.index("Resident->OfferResidentQuest(this)"))
        self.assertIn("const bool bNoContract = Resident->bAmbientVisitor ||",hud)
        self.assertIn("!Hero->SupportsResidentContract(Resident->ResidentId)",hud)
        self.assertIn('const FString QuestAction = bIslandTrader',hud)
        self.assertIn('IsValid(IslandPreview) && Resident->ActorHasTag',hud)
        self.assertIn('bNoContract ? TEXT("No contract")',hud)
        self.assertIn("bPersistentSaveWritesBlocked && !bWaterSwimming",choice)
        self.assertIn('const FString ContractStatus = bNoContract ? TEXT("None")',hud)
        self.assertIn('bNoContract ? TEXT("Talk to hear this resident',hud)
        # The save format and author-defined world geometry are untouched.
        self.assertIn('bool IsNamedMoonfallResident(FName Id)',hero)

    def test_ambient_visitors_do_not_show_false_quest_offers(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        talk=hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(int32 Choice)",1)[1].split(
            "// Bounded, persistent faction relationship API.",1)[0]
        self.assertIn("if (Resident->bAmbientVisitor)",talk)
        self.assertIn("traveler has no contract",talk)
        self.assertLess(talk.index("if (Resident->bAmbientVisitor)"),
                        talk.index("const int32 State = GetResidentQuestState("))
        self.assertIn('TEXT("No contract")',hud)
        self.assertIn('TEXT("Road encounter  |  Talk to hear their story")',hud)
        self.assertIn("Resident->bAmbientVisitor ? 2",hud)
        self.assertIn("MoonfallLivingSimulation::Severe(Weather)",npc)
        self.assertIn("const bool bSheltering=",npc)

    def test_dungeon_gap_landmark_footprints_are_safe(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        policy=(SRC/"MoonfallRoadLandmarks.h").read_text()
        self.assertIn('#include "MoonfallRoadLandmarks.h"',arena)
        self.assertIn("MoonfallRoadLandmarks::Placements",arena)
        self.assertIn("static_assert(AllLandmarksSafe()",policy)
        self.assertIn("ClearDungeonFootprint(p.X)",policy)
        self.assertIn("for (int i=0; i<5; ++i)",policy)
        # Every requested region silhouette remains outside 900-unit lanes,
        # accounting for the largest 270-unit-wide landmark primitive.
        import re
        pieces=re.findall(r'\{(-?\d+)\.f,(-?\d+)\.f,([.\d]+)f\}',policy)
        self.assertEqual(len(pieces),8)
        for x,y,scale in pieces:
            x,y=int(x),int(y)
            self.assertGreater(float(scale),0)
            self.assertLess(y,-4000)
            self.assertGreater(y,-7000)
            self.assertTrue(all(abs(x-(i-2)*1350)>=600 for i in range(5)),
                            f"Landmark {x} overlaps a dungeon lane")

    def test_ambient_encounters_require_public_road_and_unlocked_combat(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split(
            "void AMoonfallUnrealGameMode::SpawnDungeonBatch()",1)[0]
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        modal_gate=hero.split("bool AMoonfallHeroPawn::IsRoadPresentationBlocked() const",1)[1].split("\n}",1)[0]
        for flag in ("bCharacterStatsOpen","bSpellBookOpen","FocusedResident.IsValid()","IsRecentlyInCombatForAmbientAI()"):
            self.assertIn(flag,modal_gate)
        for guard in ("Hero->IsRoadPresentationBlocked()||bCombatNearby",
                      "Ground.GetComponent()!=LivingArena->DungeonRoad",
                      "Ground.ImpactNormal.Z<0.7f", "Hero->IsNearStartingSanctuary()"):
            self.assertIn(guard,pulse)
        self.assertLess(pulse.index("Ground.GetComponent()!=LivingArena->DungeonRoad"),
                        pulse.index("World->SpawnActorDeferred<AMoonfallEnemy>("))
        self.assertIn("Spawned->SetLifeSpan(0.f);",pulse)
        self.assertIn("ActiveAmbientExpiresAt=Now+100.f;",pulse)

    def test_ambient_modal_and_spawn_lifecycle_guards(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split("void AMoonfallUnrealGameMode::SetDungeonSlotReady",1)[0]
        guide=pulse.split("const bool bGuideSafe=",1)[1].split("NextResidentPulseIndex=",1)[0]
        gate=pulse.split("const bool bModal=",1)[1].split("if (!MoonfallLivingSimulation::MayEncounter(",1)[0]
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        modal_gate=hero.split("bool AMoonfallHeroPawn::IsRoadPresentationBlocked() const",1)[1].split("\n}",1)[0]
        self.assertIn("Hero->IsRoadPresentationBlocked()",gate)
        for flag in ("bCharacterRacePageOpen","bCharacterRepPageOpen","bCharacterProfessionsPageOpen","bQuestLogOpen"):
            self.assertIn("!Hero->"+flag,guide)
            self.assertIn(flag,modal_gate)
        self.assertIn("!Hero->IsActorBeingDestroyed()",pulse.split("const bool bHeroReady=",1)[0])
        enemy=pulse.split("Enemy->FinishSpawning(SpawnTransform);",1)[1].split("} else {",1)[0]
        self.assertIn("!Enemy->IsActorBeingDestroyed()",enemy)
        self.assertIn("FMath::IsFinite(Enemy->Health) && Enemy->Health>0.f",enemy)
        self.assertIn("else Enemy->Destroy();",enemy)
        self.assertLess(pulse.index("if (!IsValid(Spawned)||Spawned->IsActorBeingDestroyed())"),pulse.index("ActiveAmbientEncounter=Spawned;"))
        rejection=pulse.split("if (!IsValid(Spawned)||Spawned->IsActorBeingDestroyed())",1)[1].split("}",1)[0]
        self.assertIn("DeferFailedPlacement();",rejection)
        self.assertIn("return;",rejection)
        guard=pulse.index("if (!IsValid(Spawned)||Spawned->IsActorBeingDestroyed())")
        ownership=pulse.index("ActiveAmbientEncounter=Spawned;")
        self.assertIn("UGameplayStatics::GetPlayerPawn(this,0)!=Hero",pulse[guard:ownership])
        self.assertIn("Spawned->Destroy();",pulse[guard:ownership])

    def test_reactive_regional_danger_reuses_existing_scheduler(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split("void AMoonfallUnrealGameMode::SetDungeonSlotReady",1)[0]
        self.assertIn("StepRegionalPressure(RegionalPressure[Z]",pulse)
        self.assertIn("Hero->HasDefeatedDungeonBoss(Z,D)",pulse)
        self.assertIn("bCombatNearby&&LocalRegion==Z",pulse)
        self.assertIn("bCampaignReady=bHeroReady&&Hero->IsCompanionPartyRestoreReady()",pulse)
        self.assertLess(pulse.index("StepRegionalPressure"),pulse.index("if (!bHeroReady) return;"))
        self.assertLess(pulse.index("MayEncounter("),pulse.index("ReactiveEncounter("))
        self.assertLess(pulse.index("Ground.GetComponent()!=LivingArena->DungeonRoad"),pulse.index("ReactiveEncounter("))
        self.assertIn("PlannedEvent,CurrentWeather,Danger,RegionalBossVictories[Region]",pulse)
        self.assertNotIn("SetTimer(",pulse)
        self.assertIn('static_assert(StepRegionalPressure(58,true)==60',policy)
        self.assertIn('static_assert(ReactiveEncounter(EEvent::Monster,EWeather::Storm,10,5)==EEvent::Rescue',policy)

    def test_regional_routine_checks_exact_cautious_step_and_home_target(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        move=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("if(bRegionalHome||bRegionalWatch){Side=0.f;Front=0.f;}",move)
        self.assertIn("const FVector SafeStep=Step.GetClampedToMaxSize2D(RoutineStep);",move)
        self.assertIn("if(bUsePersonalityRoutines||bSheltering||bHoldPost||bGuide||bRoutineHome||bRegionalHome||bRegionalWatch||bRegimeWatch||Regional==RegionRoutine::CautiousWork||bReviewingCombatReport||bInvestigatingCrime||(bGuard&&FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)>FMath::Square(65.0)))",move)
        self.assertIn("const FVector End=Start+TravelStep;",move)
        self.assertIn("RoutineRetryAngle(RoutineBlockedPulses,GetTypeHash(ResidentId))",move)
        self.assertIn("Move=TravelStep;",move)
        self.assertIn("if(!RoutineLive())return;",move)
        self.assertIn("ActualMove.SizeSquared2D()>FMath::Square(RoutineStep+1.0)",move)
        self.assertIn("Hit.ImpactPoint.ContainsNaN()||Hit.ImpactNormal.ContainsNaN()",move)
        self.assertIn("ExistingGround.ImpactPoint.ContainsNaN()||ExistingGround.ImpactNormal.ContainsNaN()",move)
        self.assertIn("ExistingGround.ImpactNormal.Z<0.7",move)
        self.assertEqual(move.count("LineTraceSingleByChannel("),3)
        self.assertLess(move.index("Hit.ImpactNormal.Z<0.7"),move.index("AddActorWorldOffset(Move,true)"))
        self.assertLess(move.index("ExistingGround.ImpactPoint.Z"),move.index("AddActorWorldOffset(Move,true)"))
        self.assertIn("FVector Move=SafeStep;",move)
        self.assertIn("Move.Z=Hit.ImpactPoint.Z-ExistingGround.ImpactPoint.Z;",move)
        self.assertLess(move.index("Move.Z=Hit.ImpactPoint.Z"),move.index("AddActorWorldOffset(Move,true)"))
        self.assertLess(move.index("AddActorWorldOffset(Move,true)"),move.index("const FVector ActualMove=GetActorLocation()-MoveStart;"))
        self.assertIn("bUsePersonalityRoutines&&!ActualMove.ContainsNaN()&&ActualMove.SizeSquared2D()>1.0",move)
        self.assertIn("Facing.Yaw=FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f)",move)
        self.assertLess(move.index("ActualMove.SizeSquared2D()>1.0"),move.index("SetActorRotation(Facing)"))
        self.assertNotIn("SetTimer(",move)

    def test_resident_recent_motion_is_actual_bounded_and_read_only(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        header=(SRC/"MoonfallWorldNPC.h").read_text()
        getter=npc.split("bool AMoonfallWorldNPC::GetRecentRoutineMotion(",1)[1].split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[0]
        move=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("bool GetRecentRoutineMotion(FVector& LocalDisplacement, float& SecondsSinceStep) const;",header)
        self.assertIn("LocalDisplacement=FVector::ZeroVector;",getter)
        self.assertIn("SecondsSinceStep=0.f;",getter)
        self.assertIn("Age<0.0||Age>0.5",getter)
        self.assertIn("UnrotateVector(LastRoutineWorldDisplacement)",getter)
        self.assertIn("Local.SizeSquared2D()<=1.0",getter)
        self.assertLess(move.index("LastRoutineMotionAt=-1.0;"),move.index("if (bResidentDefeated"))
        self.assertLess(move.index("AddActorWorldOffset(Move,true)"),move.index("LastRoutineWorldDisplacement=ActualMove;"))
        self.assertLess(move.index("ActualMove.SizeSquared2D()>1.0"),move.index("LastRoutineWorldDisplacement=ActualMove;"))
        self.assertIn("GetNetMode()!=NM_DedicatedServer&&GetWorld()",move)
        self.assertNotIn("SetTimer",getter)
        self.assertNotIn("SetActor",getter)

    def test_morality_visuals_use_existing_throttled_opt_in_rig(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        refresh=hero.split("void AMoonfallHeroPawn::RefreshImmersionVisual(",1)[1].split("bool AMoonfallHeroPawn::IsOwnedEquipmentVisual(",1)[0]
        self.assertIn("GetNetMode() == NM_DedicatedServer",refresh)
        self.assertIn("NextImmersionVisualRefreshAt = Now + 0.25;",refresh)
        for field in ("Radiance","Corruption","Angelic","Demonic"):
            self.assertIn('TEXT("Morality.'+field+'")',refresh)
            self.assertIn("CharacterRig->MaterialScalars.Contains("+field+"Control)",refresh)
            write="if(b"+field+")CharacterRig->SetRigMaterialScalar("+field+"Control,Visuals."+field+");"
            self.assertIn(write,refresh)
            self.assertLess(refresh.index("NextImmersionVisualRefreshAt = Now + 0.25;"),refresh.index(write))
        self.assertIn("AlignmentVisuals(MoralityAlignment)",refresh)
        self.assertNotIn("SetTimer(",refresh)
        self.assertNotIn("SetSkeletalMesh",refresh)

    def test_native_morality_adornments_are_cosmetic_bounded_and_reversible(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        header=(SRC/"MoonfallHeroPawn.h").read_text()
        visual=hero.split("void AMoonfallHeroPawn::RefreshMoralityAdornments()",1)[1].split("void AMoonfallHeroPawn::RefreshImmersionVisual",1)[0]
        cleanup=hero.split("void AMoonfallHeroPawn::ClearMoralityAdornments()",1)[1].split("void AMoonfallHeroPawn::RefreshMoralityAdornments",1)[0]
        for token in ("AlignmentAdornmentStage(MoralityAlignment)", "Stage!=CurrentMoralityAdornmentStage", "Feather<6", "Index<6", "ECollisionEnabled::NoCollision", "SetGenerateOverlapEvents(false)", "SetCanEverAffectNavigation(false)", "GetNetMode()==NM_DedicatedServer", "!bReduceMotion", "CrownFireSystem"):
            self.assertIn(token,visual)
        self.assertIn("MoralityAdornmentPieces.Reset()",cleanup)
        self.assertIn("MoralityCrownFire->DestroyComponent()",cleanup)
        self.assertIn("MoralityCrownGlow->DestroyComponent()",cleanup)
        self.assertIn("ClearMoralityAdornments();",visual)
        self.assertIn("RefreshMoralityAdornments();",hero)
        self.assertIn("UPROPERTY(Transient) TArray<UStaticMeshComponent*> MoralityAdornmentPieces",header)
        for forbidden in ("SetSkeletalMesh", "SetTimer(", "LaunchCharacter(", "MoralityAlignment=", "SaveWorldProgress("):
            self.assertNotIn(forbidden,visual)

    def test_stronghold_travel_requires_clearance_discovery_and_safe_confirmation(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        travel=hero.split("bool AMoonfallHeroPawn::RequestStrongholdTravel()",1)[1].split("void AMoonfallHeroPawn::ToggleAtlas()",1)[0]
        self.assertIn("GetDefeatedDungeonBossCount(Zone)==5",hero)
        self.assertIn("HasDiscoveredShrine(FName(StrongholdShrineIds[Zone]))",hero)
        self.assertIn("if(Phase==MoonfallStrongholdTravel::Confirmation::Waiting)return false",travel)
        gate=hero.split("bool AMoonfallHeroPawn::CanRequestStrongholdTravel(int32 Zone) const",1)[1].split("bool AMoonfallHeroPawn::IsStrongholdTravelArmed()",1)[0]
        for token in ("IsRecentlyInCombatForAmbientAI()", "bRespawnInProgress", "bCelestialWaitInProgress", "bSpellBookOpen", "bWorldProgressSaveInProgress"):
            self.assertIn(token,gate)
        self.assertIn("CanRequestStrongholdTravel(Zone)",travel)
        self.assertIn("Hero->CanRequestStrongholdTravel(Selected)",hud)
        self.assertIn('if(Destination)return Reject(TEXT("INVALID DESTINATION"))',travel)
        self.assertIn("Enemy->GetActorLocation(),Target",travel)
        # Threat checks must use the floor-adjusted destination, not the raw shrine point.
        self.assertLess(travel.index("Target=Floor.ImpactPoint"),travel.index("Enemy->GetActorLocation(),Target"))
        self.assertLess(travel.index("Enemy->GetActorLocation(),Target"),travel.index("TeleportTo(Target"))
        self.assertIn('Reject(TEXT("INVALID TRAVEL CLOCK"))',travel)
        armed=hero.split("bool AMoonfallHeroPawn::IsStrongholdTravelArmed() const",1)[1].split("void AMoonfallHeroPawn::ResetStrongholdTravelSelection()",1)[0]
        self.assertIn("MoonfallStrongholdTravel::Phase(",armed)
        self.assertIn("CanRequestStrongholdTravel(AtlasSelectedRegion)",armed)
        policy=(SRC/"MoonfallStrongholdTravel.h").read_text()
        self.assertIn("std::isfinite(ReadyAt)",policy)
        self.assertIn("ReadyAt-Now>ArmDelay+ClockTolerance",policy)
        self.assertIn("Now>=ReadyAt+ConfirmLifetime",policy)
        self.assertIn("MoonfallStrongholdTravel::Phase(Zone,PendingStrongholdTravelZone,Now,StrongholdTravelConfirmAt)",travel)
        self.assertIn("OverlapBlockingTestByChannel(Target",travel)
        self.assertIn("TeleportTo(Target,GetActorRotation(),false,false)",travel)
        self.assertNotIn("RespawnCheckpointLocation=",travel)
        self.assertIn("CONFIRM TRAVEL [A]",hero)
        self.assertIn("GetStrongholdTravelLabel(Selected)",hud)
        self.assertIn("MoonfallStrongholdTravel::Button(Width,Height)",hud)
        self.assertIn("MoonfallStrongholdTravel::Button(PanelW,PanelH).Hit",hero)
        self.assertIn("RETURN TO MAP TO TRAVEL",hero)
        self.assertIn("StrongholdTravelStatusUntil",hero)
        self.assertIn("if (AtlasSelectedRegion != Slot / 5) {AtlasChronicleChapter = -1;ResetStrongholdTravelSelection();}",hero)
        self.assertIn("if (WorldChronicle.Valid)",hud)
        self.assertIn("static_assert(Button(300,240).Hit(151,85))",(SRC/"MoonfallStrongholdTravel.h").read_text())
        self.assertIn("CLEAR BOSSES %d/5",hero)
        self.assertIn("VISIT STRONGHOLD",hero)
        self.assertIn("StrongholdTravelConfirmAt+MoonfallStrongholdTravel::ConfirmLifetime-Now",hero)
        self.assertIn("LineTraceSingleByChannel(Floor",travel)
        self.assertIn("Floor.ImpactNormal.Z<0.7f",travel)
        self.assertIn("Bounds.Intersect(LandingBounds)",travel)
        self.assertIn("OverlapBlockingTestByProfile(Target",travel)
        self.assertIn("PendingStrongholdTravelZone=INDEX_NONE; StrongholdTravelConfirmAt=0.0;",travel)
        for site in ("waystation_ashen","waystation_moonveil","waystation_hollows","waystation_foundry","waystation_frost","waystation_eclipse"):
            self.assertIn(site,hero)
            self.assertIn(site,arena)

    def test_regional_outposts_reuse_nonblocking_waystation_geometry(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        header=(SRC/"MoonfallArena.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("OutpostStage({75,60})==EOutpost::Bastion",policy)
        self.assertIn("OutpostStage({75,24})==EOutpost::Refuge",policy)
        self.assertIn("OutpostStage({-1,-1})==EOutpost::Unrecorded",policy)
        self.assertIn("AppliedWaystationOutpost[6]",header)
        self.assertIn("AppliedWaystationWelfare[Zone]==Tier&&AppliedWaystationOutpost[Zone]==OutpostTier",arena)
        self.assertIn("WelfarePillarScale(Welfare)*OutpostPillarScale(Outpost)",arena)
        self.assertIn("RegionalWaystationRuins->SetCollisionEnabled(ECollisionEnabled::NoCollision)",arena)
        self.assertIn("RegionalWaystationRuins->SetCanEverAffectNavigation(false)",arena)
        self.assertIn("OutpostLabel(OutpostStage(Territory))",hud)

    def test_territorial_influence_and_recovery_preserve_combat_pressure(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("TerritoryControl(1,2,{60,0},1023,0,4).Influence==100",policy)
        self.assertIn("TerritoryControl(2,2,{30,75},0,0,0).Influence==0",policy)
        self.assertIn("TerritorialRecovery(20,2,2,1023,2,4,true)==20",policy)
        self.assertIn("TerritorialRecovery(1,2,2,1023,2,4,false)==0",policy)
        self.assertIn("if(RecordedGovernment!=0)",mode)
        self.assertIn("TerritorialRecovery(RegionalPressure[Z],RecordedGovernment,Z",mode)
        self.assertIn("Regional Defense Patrol",mode)
        self.assertIn("TerritoryControl(Hero->RecordedChronicleEnding,Selected",hud)
        self.assertIn("Defense %d | Unrest %d",hud)

    def test_regional_security_preserves_event_budget_and_protected_residents(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("RegionalSecurity(2,2,60,0,0,0).Unrest==75",policy)
        self.assertIn("RegionalSecurity(1,2,40,1023,0,4).Unrest==5",policy)
        self.assertIn("SecurityEncounter(EEvent::Dispute,EWeather::Clear,{30,70},true,3)==EEvent::Patrol",policy)
        self.assertIn("SecurityEncounter(EEvent::Rescue,EWeather::Clear,{30,70},false,3)==EEvent::Rescue",policy)
        self.assertIn("SecurityEncounter(EEvent::Patrol,EWeather::Clear,{30,70},false,3)==EEvent::Patrol",policy)
        self.assertIn("SecurityEncounter(SupplyEvent,CurrentWeather,Security,bTradePact,Phase",mode)
        self.assertIn("PlannedEvent==MoonfallLivingSimulation::EEvent::Dispute",mode)
        self.assertIn("MoonfallRegionalConflict",mode)
        self.assertIn("SecurityLabel(Security)",hud)
        self.assertIn("Guard %d | Unrest %d",hud)

    def test_integrated_political_market_and_government_reader(self):
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        ui=(SRC/"MoonfallChronicleUI.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("static_assert(MarketPricesSafe()",money)
        self.assertIn("Price!=MerchantConfirmPrice||!Candidate.Debit(Price)",hero)
        self.assertIn("TreasuryCredit(PreviousTreasury,Market.Levy)",hero)
        self.assertIn("PoliticalWelfare(2,2,1023,4,3)==4",policy)
        self.assertIn("GetRegionalPoliticalWelfare(",npc)
        self.assertIn("GetRegionalPoliticalWelfare(Zone)",arena)
        self.assertIn("NextChapter(6,0,1,true)==7",ui)
        self.assertIn("Card.TabWidth*Card.TabCount",ui)
        self.assertIn("if(bPoliticalPage)",hud)
        self.assertIn("REGIONAL GOVERNMENT",hud)
        self.assertIn("MoonfallSupplyEscort::ReturnSeconds(Now,SupplyEscortLastNearbyAt)==0",mode)
        self.assertIn('EscortLabel=bRelief?TEXT("RELIEF ESCORT"):TEXT("SUPPLY ESCORT")',mode)
        self.assertIn('FString::Printf(TEXT("%s %d%% | %ds | %s"),EscortLabel,Progress,',mode)
        self.assertIn("MoonfallSupplyEscort::DeliverySeconds(Now,ActiveAmbientExpiresAt)",mode)

    def test_interrupted_supply_route_consumes_pending_token_once(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        failure=mode.split("void AMoonfallUnrealGameMode::ResolveFailedSupplyRoute()",1)[1].split("bool AMoonfallUnrealGameMode::CanOfferSupplyEscort(",1)[0]
        self.assertIn("bool bActiveSupplyRelief=false;",header)
        self.assertIn("const int32 FailedRegion=ActiveSupplyRegion;",failure)
        self.assertIn("const bool bRelief=bActiveSupplyRelief;",failure)
        self.assertLess(failure.index("ActiveSupplyRegion=INDEX_NONE;"),failure.index("TradeStrainAfterFailure("))
        self.assertIn("FailedRegion>=0&&FailedRegion<DungeonZoneCount",failure)
        self.assertIn("RegionalTradeStrain[FailedRegion],bRelief",failure)
        self.assertIn("SupplyEscortLastNearbyAt=-1.f",failure)
        self.assertIn("bActiveSupplyRelief=bReliefCaravan;",mode)
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split("void AMoonfallUnrealGameMode::SetDungeonSlotReady(",1)[0]
        self.assertEqual(pulse.count("ResolveFailedSupplyRoute();"),5)
        discontinuity=pulse.split("!MoonfallSupplyEscort::ContinuousPosition(",1)[1].split("if(SupplyEscortOwner.IsValid())",1)[0]
        self.assertIn("ResolveFailedSupplyRoute();",discontinuity)
        invalid_move=pulse.split("!MoonfallSupplyEscort::CreditableMove(",1)[1].split("const bool bForward=",1)[0]
        self.assertIn("ResolveFailedSupplyRoute();",invalid_move)
        self.assertIn("return;",invalid_move)
        self.assertIn("if (!IsValid(Active) || Active->IsActorBeingDestroyed()) {\n   ResolveFailedSupplyRoute();",pulse)
        retire=pulse.split("if (MoonfallLivingSimulation::ShouldRetireAmbient(",1)[1].split("Active->Destroy();",1)[0]
        self.assertIn("ResolveFailedSupplyRoute();",retire)
        self.assertIn("ActiveAmbientEncounter.Reset();",retire)
        self.assertIn("ActiveSupplyRegion=INDEX_NONE;bActiveSupplyRelief=false;",mode)
        self.assertNotIn('TEXT("TOO LATE TO ESCORT")',mode)

    def test_supply_escort_offer_requires_remaining_travel_budget(self):
        policy=(SRC/"MoonfallSupplyEscortPolicy.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        offer=mode.split("bool AMoonfallUnrealGameMode::CanOfferSupplyEscort(",1)[1].split("bool AMoonfallUnrealGameMode::IsSupplyEscortActive",1)[0]
        self.assertIn("FeasibleOffer(GetWorld()->GetTimeSeconds(),ActiveAmbientExpiresAt,",offer)
        self.assertIn("std::ceil(Travel/75.0)+1.0",policy)
        self.assertIn("Expiry-Now>Minimum",policy)
        self.assertIn("if(!Offer(Now,Expiry,Distance))return false;",policy)
        self.assertNotIn('TEXT("TOO LATE TO ESCORT")',mode)
        self.assertIn('Hold?Hold:CanOfferSupplyEscort(Visitor)?TEXT("APPROACH TO TALK"):TEXT("IN TRANSIT")',mode)
        self.assertIn("!CanOfferSupplyEscort(Trader)",mode)
        self.assertIn("AdvanceFollowerToward(ActiveSupplyDestination,Now,40.f,75.f)",mode)
        self.assertIn("&AMoonfallUnrealGameMode::PulseLivingWorld, 4.f, true, 4.f",mode)

    def test_supply_escort_rewards_are_once_per_region_and_saved(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        self.assertIn("EscortArrivalEligible(3,5)&&!EscortArrivalEligible(2,3)",policy)
        self.assertIn("RegionalEscortRewardMask=0",save)
        self.assertIn("RegionalEscortRewardMask=Save->RegionalEscortRewardMask",hero)
        reward=hero.split("bool AMoonfallHeroPawn::AwardSupplyEscortCoins(",1)[1].split("double AMoonfallHeroPawn::GetCelestialClockSeconds",1)[0]
        self.assertIn("const bool bMilestone=bPoliticalReward&&!(BeforeMask&Bit)",reward)
        self.assertIn("Wallet.Credit(MoonfallMoney::BoundedRewardCredit(MoonfallLivingSimulation::EscortCoinReward(bMilestone,bRelief),Before))",reward)
        self.assertIn("if(bMilestone)RegionalEscortRewardMask|=Bit",reward)
        self.assertIn("SupplyRouteLength(Region,Phase,bTradePact)",mode)
        self.assertIn("SupplyRouteLifetime(static_cast<int32>(ActiveSupplyInitialDistance))",mode)
        self.assertIn("RegionalEscortRewardMask|=Bit",reward)
        self.assertIn("BeforeAlignment,MoonfallWorldPolicy::MoralityChoice::KeepPromise,true,false",reward)
        self.assertLess(reward.index("MoralityAlignment=MoonfallWorldPolicy::AlignmentAfterChoice"),reward.index("if(!SaveWorldProgress())"))
        rollback=reward.split("if(!SaveWorldProgress())",1)[1].split("return bPaid;",1)[0]
        for token in ("WalletCopper=Before","RegionalEscortRewardMask=BeforeMask","MoralityAlignment=BeforeAlignment","return false;"):
            self.assertIn(token,rollback)
        self.assertNotIn("if(!Wallet.Credit",reward)
        self.assertEqual(reward.count("SaveWorldProgress()"),1)
        self.assertLess(reward.index("if(!SaveWorldProgress())"),reward.index("if(OutCommitted)*OutCommitted=true"))
        self.assertIn("if(OutCommitted)*OutCommitted=false",reward)
        self.assertIn("MoonfallSupplyEscort::DeliverySeconds(Now,ActiveAmbientExpiresAt)",mode)
        self.assertIn("Trader->bSupplyCaravan=false",mode)
        self.assertIn("personal reward could not be saved",mode)
        self.assertIn("SupplyEscortOwner.Get()==Hero",mode)
        self.assertIn("EscortArrivalEligible(SupplyEscortNearbySteps,SupplyEscortTotalSteps)",mode)
        self.assertIn("bEscortComplete&&Hero->AwardSupplyEscortCoins(DeliveredRegion,bRelief,&bDeedCommitted)",mode)
        self.assertIn("Escort supply trader",hud)

    def test_supply_escort_rejects_relocated_caravan_before_credit(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertIn("if (!World || World->IsPaused()) return;",pulse)
        move=pulse.split("const bool bArrived=Trader->AdvanceFollowerToward",1)[1]
        guard=move.split("!MoonfallSupplyEscort::CreditableMove(",1)[1].split("++SupplyEscortTotalSteps",1)[0]
        self.assertIn("ResolveFailedSupplyRoute();",guard)
        self.assertIn("return;",guard)
        self.assertLess(move.index("CreditableMove("),move.index("AwardSupplyEscortCoins("))
        self.assertLess(move.index("if(World->IsPaused())return;"),move.index("CreditableMove("))
        self.assertIn("RoadStallCount(ActiveSupplyStalls,bForward,bArrived)",move)
        self.assertIn("RetryRoadDetour(ActiveSupplyStalls)",move)
        self.assertIn("Trader->NextFollowerPathAt=Now+5.f;",move)
        self.assertNotIn('TEXT("REROUTING")',mode)
        self.assertIn('Trader->LivingIntent=TEXT("Rerouting caravan")',mode)
        self.assertEqual(move.split("if (MoonfallLivingSimulation::ShouldRetireAmbient",1)[0].count("AdvanceFollowerToward("),0)

    def test_supply_route_continuity_between_pulses(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertIn("ActiveSupplyVerifiedPosition=Spawned->GetActorLocation()",pulse)
        self.assertLess(pulse.index("ContinuousPosition("),pulse.index("const bool bArrived=Trader->AdvanceFollowerToward"))
        move=pulse.split("const bool bArrived=Trader->AdvanceFollowerToward",1)[1]
        self.assertLess(move.index("CreditableMove("),move.index("ActiveSupplyVerifiedPosition=AfterMove"))
        self.assertLess(move.index("ActiveSupplyVerifiedPosition=AfterMove"),move.index("++SupplyEscortTotalSteps"))
        offer=mode.split("bool AMoonfallUnrealGameMode::CanOfferSupplyEscort(",1)[1].split(
            "bool AMoonfallUnrealGameMode::IsSupplyEscortActive",1)[0]
        self.assertIn("ContinuousPosition(",offer)

    def test_regional_delivery_requires_live_unpaused_authority(self):
        mode=(SRC/"MoonfallNorthPreviewGameMode.h").read_text()
        delivery=mode.split("bool DeliverRegionalContract(int32 Id)",1)[1].split("bool ConsumeProvision()",1)[0]
        self.assertIn("HasAuthority()&&GetWorld()&&!GetWorld()->IsPaused()&&Regions.Complete(Id)&&Workshop.Deliver(Id,Gathering,GrottoGear)",delivery)
        self.assertIn("bProfessionDirty|=OK; return OK;",delivery)

    def test_moving_supply_delivery_uses_existing_ambient_slot(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("CaravanDestinationX(-20000.f,0,-1.f)==-19520.f",policy)
        self.assertIn("!CanAdvanceCaravan(EWeather::Storm,0,false,false)",policy)
        self.assertIn("!CanAdvanceCaravan(EWeather::Clear,0,true,false)",policy)
        self.assertIn("DeliveredSupplyPressure(2)==0",policy)
        self.assertIn("Trader->AdvanceFollowerToward(ActiveSupplyDestination,Now,40.f,75.f)",mode)
        arrival=mode.split("if(bArrived&&!AfterMove.ContainsNaN()",1)[1].split("Trader->Greeting",1)[0]
        self.assertIn("MoonfallSupplyEscort::Arrived(FVector::Dist2D(AfterMove,ActiveSupplyDestination)", "if(bArrived&&!AfterMove.ContainsNaN()"+arrival)
        self.assertIn("SupplyEscortOwner.Get()==Hero",arrival)
        self.assertIn("EscortArrivalEligible(SupplyEscortNearbySteps,SupplyEscortTotalSteps)",arrival)
        self.assertLess(arrival.index("SupplyEscortOwner.Reset();"),arrival.index("Hero->AwardSupplyEscortCoins("))
        self.assertIn("AfterMove.Z-ActiveSupplyDestination.Z",arrival)
        escort=(SRC/"MoonfallSupplyEscortPolicy.h").read_text()
        self.assertIn("Distance<=40.0",escort)
        self.assertIn("std::abs(Height)<=150.0",escort)
        self.assertIn("Expiry>Now",escort)
        self.assertIn("std::isfinite(Now)&&std::isfinite(Expiry)&&Now>=0.0",escort)
        self.assertIn("20.0-(Now-LastNearby)",escort)
        self.assertIn("std::ceil(Remaining)",escort)
        self.assertIn("MoonfallSupplyEscort::ReturnSeconds(Now,SupplyEscortLastNearbyAt)==0",mode)
        hint=mode.split("FString AMoonfallUnrealGameMode::GetNearbyAmbientEventHint(",1)[1].split("void AMoonfallUnrealGameMode::RegisterLivingResident",1)[0]
        for token in ("RETURN %ds","WEATHER HOLD","DANGER HOLD","ROUTE UNAVAILABLE",
                      "MoonfallSupplyEscort::ReturnSeconds(Now,SupplyEscortLastNearbyAt)",
                      "MoonfallSupplyEscort::Live(Now,ActiveAmbientExpiresAt)","ActiveSupplyRegion<DungeonZoneCount"):
            self.assertIn(token,hint)
        self.assertIn("DeliveredSupplyPressure(RegionalPressure[ActiveSupplyRegion])",arrival)
        self.assertIn("ActiveSupplyRegion=INDEX_NONE",arrival)
        self.assertIn("MoonfallSupplyEscort::Live(Now,ActiveAmbientExpiresAt)",mode)
        self.assertIn("const int32 RouteDanger=GetRegionalDanger(ActiveSupplyRegion);",mode)
        self.assertIn("RouteDanger,bTalkingToVisitor,bCombatNearby)&&bInTravelRange",mode)
        for intent, label in (("Sheltering from combat","COMBAT HOLD"),
                              ("Speaking with traveler","CONVERSATION HOLD"),
                              ("Road obstructed","ROAD OBSTRUCTED")):
            self.assertIn('Trader->LivingIntent=TEXT("'+intent+'")',mode)
            self.assertIn('Visitor->LivingIntent==TEXT("'+intent+'")?TEXT("'+label+'")',hint)
        self.assertIn("else if(RouteDanger>=65)",mode)
        self.assertIn("else if(MoonfallLivingSimulation::Severe(Weather))",mode)
        self.assertIn("const bool bForward=MoonfallSupplyEscort::ForwardStep(",mode)
        self.assertIn("RoadStallCount(ActiveSupplyStalls,bForward,bArrived)",mode)
        self.assertIn('if(ActiveSupplyStalls>0)Trader->LivingIntent=TEXT("Road obstructed")',mode)
        movement=mode.split("const int32 MovingRegion=ActiveSupplyRegion;",1)[1].split("if(bArrived&&!AfterMove.ContainsNaN()",1)[0]
        for guard in ("ActiveSupplyRegion!=MovingRegion","ActiveSupplyRegion>=DungeonZoneCount",
                      "ActiveSupplyDestination!=MovingDestination","ActiveAmbientExpiresAt!=MovingExpiry",
                      "MoonfallSupplyEscort::Live(World->GetTimeSeconds(),ActiveAmbientExpiresAt)"):
            self.assertLess(movement.index(guard),movement.index("++SupplyEscortTotalSteps"))
        self.assertLess(arrival.index("ActiveSupplyRegion=INDEX_NONE"),arrival.index("AwardSupplyEscortCoins("))
        self.assertLess(arrival.index("SupplyEscortTotalSteps=0"),arrival.index("AwardSupplyEscortCoins("))
        self.assertLess(arrival.index("ActiveSupplyRegion=INDEX_NONE"),arrival.index("Trader->bSupplyCaravan=false;"))
        self.assertLess(arrival.index("TradeStrainAfterDelivery("),arrival.index("Trader->bSupplyCaravan=false;"))
        self.assertLess(arrival.index("Trader->bSupplyCaravan=false;"),arrival.index("AwardSupplyEscortCoins("))
        self.assertEqual(arrival.count("Trader->bSupplyCaravan=false;"),1)
        post=arrival.split("Hero->AwardSupplyEscortCoins(DeliveredRegion,bRelief,&bDeedCommitted);",1)[1]
        for guard in ("IsActorBeingDestroyed()","GetWorld()!=World","ActiveAmbientEncounter.Get()!=Trader",
                      "ActiveSupplyRegion!=INDEX_NONE","UGameplayStatics::GetPlayerPawn(this,0)!=Hero"):
            self.assertLess(post.index(guard),post.index('Trader->LivingIntent=TEXT("Delivery complete")'))

    def test_regional_supply_reuses_danger_and_exact_levy_quote(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("RegionalSupply(0,1,65,3)==ESupply::Critical",policy)
        self.assertIn("MarketSupply(0,0,25,0,40)==ESupply::Critical",policy)
        self.assertIn("TradeStrainAfterRaid(RegionalTradeStrain[ActiveSupplyRegion])",mode)
        self.assertIn("TradeStrainAfterDelivery(RegionalTradeStrain[DeliveredRegion],bEscortComplete)",mode)
        self.assertIn("TradeStrainAfterReliefDelivery(RegionalTradeStrain[DeliveredRegion],bEscortComplete)",mode)
        self.assertIn("TradeStrainAfterReliefDelivery(40,false)==20",policy)
        self.assertIn("TradeStrainAfterReliefDelivery(40,true)==12",policy)
        self.assertIn("TradeStrainAfterReliefDelivery(5,false)==0",policy)
        delivery=mode.split("if(bArrived&&!AfterMove.ContainsNaN()",1)[1].split("Trader->Greeting",1)[0]
        self.assertLess(delivery.index("ActiveSupplyRegion=INDEX_NONE"),delivery.index("TradeStrainAfterReliefDelivery"))
        self.assertLess(delivery.index("TradeStrainAfterReliefDelivery"),delivery.index("AwardSupplyEscortCoins"))
        self.assertIn('const bool bRelief=Trader->ActorHasTag(FName(TEXT("MoonfallReliefCaravan")));',delivery)
        self.assertIn("TradeStrainAfterFailure(",mode)
        self.assertIn("!bWaitForEscort&&Trader->bAmbientVisitor",mode)
        self.assertIn("WaitForEscort(",mode)
        self.assertIn("TradeStrainAfterFailure(38,true)==40",policy)
        self.assertIn("RecoverTradeStrain(RegionalTradeStrain[Z])",mode)
        self.assertIn("RecoverConnectedTradeStrain(",mode)
        self.assertIn("TradeDanger,TradeWeather,bCombatNearby&&LocalRegion==Z",mode)
        self.assertIn("RecoverConnectedTradeStrain(40,1,0,3,0,EWeather::Clear,false)==38",policy)
        self.assertIn("RecoverConnectedTradeStrain(40,1,1,15,34,EWeather::Clear,false)==37",policy)
        self.assertIn("RecoverConnectedTradeStrain(40,1,0,3,0,EWeather::Storm,false)==39",policy)
        self.assertIn("RecoverConnectedTradeStrain(40,1,0,3,0,EWeather::Clear,true)==39",policy)
        recovery=mode.split("if(bRecoverTrade){",1)[1].split("RegionalPressure[Z]=MoonfallLivingSimulation::StepRegionalPressure",1)[0]
        self.assertIn("if(RecordedGovernment!=0)",recovery)
        self.assertIn("Hero->RegionalTreatyMask",recovery)
        self.assertIn("else RegionalTradeStrain[Z]=MoonfallLivingSimulation::RecoverTradeStrain",recovery)
        self.assertIn("Phase(Now,20.f)",mode)
        self.assertIn("ReliefEncounter(SecurityEvent,CurrentWeather,Danger,Market",mode)
        self.assertIn("NeedsReliefCargo(CurrentWeather,Danger,Market,GetRegionalTradeStrain(Region))",mode)
        self.assertIn("Event==MoonfallLivingSimulation::EEvent::Merchant",mode)
        self.assertIn("event==EEvent::Dispute&&NeedsReliefCargo(weather,danger,supply,strain)",policy)
        self.assertIn("NeedsReliefCargo(EWeather::Clear,49,ESupply::Scarce,8)",policy)
        self.assertIn("!NeedsReliefCargo(EWeather::Clear,50,ESupply::Critical,40)",policy)
        self.assertIn("!NeedsReliefCargo(EWeather::Snow,30,ESupply::Critical,40)",policy)
        self.assertIn("Relief Caravan Trader",mode)
        self.assertIn("MoonfallReliefCaravan",mode)
        self.assertIn("RELIEF ESCORT",mode)
        self.assertIn("EscortCoinReward(false,true)==150",policy)
        self.assertIn("Mode->GetRegionalTradeStrain(Zone)",hero)
        self.assertIn("SupplyEncounter(EEvent::Rescue,EWeather::Clear,0,EDiplomacy::Accord,true)==EEvent::Rescue",policy)
        self.assertIn("SupplyStockPrice(MaxCoins,110)==0",money)
        quote=hero.split("int64 AMoonfallHeroPawn::GetMerchantTradeQuote() const",1)[1].split("FString AMoonfallHeroPawn::GetMerchantTradeItemText",1)[0]
        buy=hero.split("bool AMoonfallHeroPawn::BuyMerchantItem()",1)[1].split("bool AMoonfallHeroPawn::IsBagUpgradeConfirmationCurrent()",1)[0]
        self.assertIn("GetMerchantMarketQuote(GetMerchantStockCode()).Price",quote)
        self.assertIn("GetMerchantMarketQuote(Code)",buy)
        self.assertIn("GetMerchantSupplyPercent(),GetMerchantDiplomaticDiscount(),GetMerchantChronicleRegime()",hero)
        self.assertIn("TreasuryCredit(PreviousTreasury,Market.Levy)",buy)
        self.assertIn("SupplyEncounter(DiplomaticEvent,CurrentWeather,Danger,Relation,bTradePact)",mode)
        self.assertIn("SupplyLabel(Supply)",hud)

    def test_atlas_market_status_respects_discovery_and_recorded_government(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        market=hud.split("const int32 MarketGovernment=",1)[1].split("// Preserve the danger and fog line",1)[0]
        for token in ("MoonfallChronicle::RecordedEnding(", "MarketSupply(Zone,MarketGovernment,Danger",
                      "MarketGovernment?Hero->RegionalTreatyMask:0",
                      "(Revealed>0||Discovered>0)&&Supply!=MoonfallLivingSimulation::ESupply::Unknown",
                      "bKnownMarket&&Surcharge>0&&AtlasSidebarWidth>=205.f",
                      'TEXT("CRITICAL"):TEXT("SCARCE")',
                      "bKnownMarket&&Supply==MoonfallLivingSimulation::ESupply::Connected&&AtlasSidebarWidth>=205.f",
                      "TRADE LINKED","RegionalDangerName(Danger)"):
            self.assertIn(token,market)

    def test_merchant_shortage_prices_use_authored_road_province(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        price=hero.split("int32 AMoonfallHeroPawn::GetMerchantSupplyPercent() const",1)[1].split("FString AMoonfallHeroPawn::GetMerchantStandingText()",1)[0]
        for guard in ("!CanOpenCoinMerchant()", "!IsValid(Resident)", "!IsValid(Mode)",
                      "Resident->SettlementId.IsNone()", 'Resident->SettlementId==FName(TEXT("Firstlight"))',
                      "Resident->AuthoredHomeLocation.ContainsNaN()", "Resident->AuthoredHomeLocation.Y>-1800.f",
                      "Zone<0||Zone>=MoonfallLivingSimulation::RegionCount"):
            self.assertLess(price.index(guard),price.index("MarketSupply("))
        self.assertIn("Mode->GetRegionalTradeStrain(Zone)",price)
        self.assertIn("Regime?RegionalTreatyMask:0",price)

    def test_local_market_news_preserves_personal_and_quest_priority(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        market=npc.split("// Market news is a read-only local observation",1)[1].split("// Alignment acknowledgement",1)[0]
        for guard in ("!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor",
                      'Disposition!=TEXT("Hostile")', 'SettlementId!=FName(TEXT("Firstlight"))',
                      '!ActorHasTag(FName(TEXT("MoonfallIslandPreview")))',
                      "AuthoredHomeLocation.Y<=-1800.f","Danger>=0&&Danger<65",
                      "Hero->IsCompanionPartyRestoreReady()","Government?Hero->RegionalTreatyMask:0",
                      "TradeMode->GetRegionalTradeStrain(Region)"):
            self.assertIn(guard,market)
        for state in ("ESupply::Critical","ESupply::Scarce","ESupply::Connected&&bService"):
            self.assertIn(state,market)
        self.assertIn("Reaction.ToString()+MarketLine",market)
        self.assertIn("bMemorySpoken=true",market)
        self.assertLess(npc.index("// Local welfare is independent"),npc.index("// Market news is a read-only local observation"))
        self.assertLess(npc.index("// Public aftermath is subordinate"),npc.index("// Market news is a read-only local observation"))
        self.assertNotIn("AdjustNpcRelationship",market)
        self.assertNotIn("SaveWorldProgress",market)

    def test_diplomatic_influence_requires_completed_treaties(self):
        simulation=(SRC/"MoonfallLivingSimulation.h").read_text()
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("DiplomaticInfluenceRank(1)==0",simulation)
        self.assertIn("DiplomaticInfluenceRank(1023)==5",simulation)
        self.assertIn("RegionalTradePrivilege(1023,2)==5",simulation)
        self.assertIn("StockLevy(DiplomaticStockPrice(100,5),2)==10",money)
        quote=hero.split("int64 AMoonfallHeroPawn::GetMerchantTradeQuote() const",1)[1].split("FString AMoonfallHeroPawn::GetMerchantTradeItemText",1)[0]
        self.assertIn("GetMerchantMarketQuote(",quote)
        self.assertLess(quote.index("MerchantTradeMode==2"),quote.index("GetMerchantMarketQuote("))
        buy=hero.split("bool AMoonfallHeroPawn::BuyMerchantItem()",1)[1].split("bool AMoonfallHeroPawn::IsBagUpgradeConfirmationCurrent()",1)[0]
        self.assertIn("GetMerchantMarketQuote(Code)",buy)
        self.assertIn("TreasuryCredit(PreviousTreasury,Market.Levy)",buy)
        self.assertIn("InfluenceTitle(Rank)",hud)

    def test_diplomatic_quest_chain_is_derived_and_bounded(self):
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("DiplomacyStart=PathStart+PathCount",journal)
        self.assertIn("NextDiplomaticQuest(1023)==-1",journal)
        self.assertIn("NextDiplomaticQuest(RegionalTreatyMask)",hero)
        self.assertIn("Mask.Add(J::DiplomacyStart+Diplomatic)",hero)
        self.assertIn("ResidentSlots+LocalReserve+(bTrackPath?1:0)<J::MaxTracked",hero)
        self.assertIn("J::HasLocalGoal(Seen,Won,LocalRegion)",hero)
        self.assertIn("J::ResidentTrackingSlots(C,bLocalGoal)",hero)
        self.assertIn("J::DiplomacyProgress(Hero->RegionalTreatyMask",hud)
        self.assertIn("Obtain both delegate signatures",hud)

    def test_bilateral_treaties_require_both_distinct_delegate_signatures(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        self.assertIn("TreatyComplete(3,0)&&!TreatyComplete(1,0)&&!TreatyComplete(3,1)",policy)
        self.assertIn("!ValidTreatyMask(1024,1)&&!ValidTreatyMask(1,0)",policy)
        self.assertIn("RegionalTreatyMask=0",save)
        self.assertIn("ValidTreatyMask(Save->RegionalTreatyMask,Save->RecordedChronicleEnding)",hero)
        self.assertIn("RegionalTreatyMask=Save->RegionalTreatyMask",hero)
        sign=hero.split("bool AMoonfallHeroPawn::EndorseRegionalTreaty(",1)[1].split("int32 AMoonfallHeroPawn::GetResidentContextRowCount()",1)[0]
        self.assertIn("if(RegionalTreatyMask&Signature)return false",sign)
        self.assertIn("if(!SaveWorldProgress()){RegionalTreatyMask=Previous;return false;}",sign)
        self.assertIn("!Resident->CanHeroInteract(this)",sign)
        self.assertIn("TreatyRelation(BaseRelation,Hero->RegionalTreatyMask",mode)
        self.assertIn("GetDiplomaticChoiceText(Row)",hud)
        self.assertIn("TreatyRelation(BorderRelation(Selected,Selected-1",hud)

    def test_diplomacy_uses_existing_danger_and_encounter_budget(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("BorderRelation(1,0,1,0,65)==BorderRelation(0,1,1,65,0)",policy)
        self.assertIn("BorderRelation(1,3,3,0,65)==EDiplomacy::Unknown",policy)
        self.assertIn("DiplomaticEncounter(EEvent::Merchant,EWeather::Storm,0,EDiplomacy::Rival)==EEvent::Merchant",policy)
        self.assertIn("DiplomaticEncounter(EEvent::Rescue,EWeather::Clear,0,EDiplomacy::Rival)==EEvent::Rescue",policy)
        self.assertIn("RegimeEncounter(ReactiveEvent,CurrentWeather,Danger,Regime)",mode)
        self.assertIn("DiplomaticEncounter(RegimeEvent,CurrentWeather,Danger,Relation)",mode)
        self.assertIn("BorderNeighbor(Region,CandidateOffset)",mode)
        self.assertIn("BorderRelation(Selected,Selected-1",hud)
        self.assertIn("BorderRelation(Selected,Selected+1",hud)

    def test_regional_leadership_reuses_protected_authored_residents(self):
        policy=(SRC/"MoonfallChronicle.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        for delegate in ("waystation_ashen_artisan","waystation_moonveil_scholar",
                         "waystation_hollows_tinker","waystation_foundry_tinker",
                         "waystation_frost_scholar","waystation_eclipse_elder"):
            for source in (policy,arena,journal):
                self.assertIn(delegate,source)
        self.assertIn("RecordedEnding(ending,discovered,defeated)?&Governments",policy)
        office=npc.split("// Existing delegates retain their native roles",1)[1].split("// Public aftermath",1)[0]
        self.assertIn("!bWarningSpoken&&!bAmbientVisitor",office)
        self.assertIn("RegionalDelegates[Zone].Id",office)
        self.assertIn("Government->Address",office)
        self.assertNotIn("SocialRole=",office)
        self.assertNotIn("SaveWorldProgress(",office)
        self.assertIn("RegionalGovernment(Selected,Hero->RecordedChronicleEnding",hud)

    def test_provincial_development_spends_only_funded_reserves(self):
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("DevelopmentCost(int rank)",money)
        self.assertIn("InvestDevelopment(999,0).Rank==0",money)
        self.assertIn("ValidDevelopment(Rank,Save->RecordedChronicleEnding)",hero)
        self.assertIn("RegionalDevelopmentRanks=Save->RegionalDevelopmentRanks",hero)
        purchase=hero.split("bool AMoonfallHeroPawn::BuyMerchantItem()",1)[1].split("bool AMoonfallHeroPawn::IsBagUpgradeConfirmationCurrent()",1)[0]
        self.assertLess(purchase.index("InvestDevelopment(PreviousTreasury+CollectedLevy,PreviousDevelopmentRank)"),purchase.index("if(!SaveWorldProgress())"))
        self.assertIn("RegionalDevelopmentRanks[TreasuryRegion]=PreviousDevelopmentRank",purchase)
        self.assertIn("GetRegionalPoliticalWelfare(MoonfallLivingSimulation::RegionFromWorldX",npc)
        self.assertIn("DevelopmentWelfare(Development,RecordedChronicleEnding)",hero)
        self.assertIn("Public works: %d/3",hud)

    def test_regional_treasury_only_records_committed_levies(self):
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("RegionalTreasuryCopper={0,0,0,0,0,0}",save)
        self.assertIn("ValidTreasury(Balance,Save->RecordedChronicleEnding)",hero)
        self.assertIn("RegionalTreasuryCopper=Save->RegionalTreasuryCopper",hero)
        self.assertIn("Save->RegionalTreasuryCopper=RegionalTreasuryCopper",hero)
        purchase=hero.split("bool AMoonfallHeroPawn::BuyMerchantItem()",1)[1].split("bool AMoonfallHeroPawn::IsBagUpgradeConfirmationCurrent()",1)[0]
        self.assertIn("MerchantTradeMode==1&&GetMerchantChronicleRegime()==2",purchase)
        self.assertIn("RegionFromWorldX(Resident->AuthoredHomeLocation.X)",purchase)
        self.assertIn("TreasuryCredit(PreviousTreasury,Market.Levy)",purchase)
        self.assertLess(purchase.index("PreviousTreasury+CollectedLevy"),purchase.index("if(!SaveWorldProgress())"))
        self.assertIn("RegionalTreasuryCopper[TreasuryRegion]=PreviousTreasury;",purchase)
        self.assertIn("StockLevy(101,2)==11",money)
        self.assertIn("TreasuryCredit(MaxCoins-3,10)==3",money)
        self.assertIn("Levy reserve:",hud)

    def test_chronicle_regime_prices_only_new_stock(self):
        money=(SRC/"MoonfallMoney.h").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        quote=hero.split("int64 AMoonfallHeroPawn::GetMerchantTradeQuote() const",1)[1].split("FString AMoonfallHeroPawn::GetMerchantTradeItemText",1)[0]
        self.assertIn("GetMerchantMarketQuote(",quote)
        self.assertLess(quote.index("MerchantTradeMode==2"),quote.index("GetMerchantMarketQuote("))
        self.assertIn("MoonfallMoney::Valid(Entry.Price)?Entry.Price:0",quote)
        self.assertIn("MerchantTradeMode==0)return GetMerchantSaleQuote()",quote)
        self.assertIn("RecordedEnding(RecordedChronicleEnding",hero)
        self.assertIn("Relief -10%",hero)
        self.assertIn("Levy +10%",hero)
        self.assertIn("RegimePurchasePrice(MaxCoins,2)==0",money)
        self.assertIn("GetMerchantTradeQuote(),EquipmentInventoryRevision",hero)
        self.assertIn("Price!=MerchantConfirmPrice||!Candidate.Debit(Price)",hero)

    def test_chronicle_regime_respects_existing_simulation_budget(self):
        policy=(SRC/"MoonfallLivingSimulation.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("if(Severe(weather)||danger<0||danger>=35)return event",policy)
        self.assertIn("GetRegionalPoliticalWelfare(MoonfallLivingSimulation::RegionFromWorldX",npc)
        self.assertIn("CachedChronicleRegime=0",npc)
        self.assertIn("RegimeGuardWatch(CachedChronicleRegime,GetLocalRegionalDanger()",npc)
        self.assertIn("if((bRegionalWatch||bRegimeWatch)&&Watch==WatchPoint::Unchanged)",npc)
        self.assertIn("bRegionalWatch||bRegimeWatch||Regional==RegionRoutine::CautiousWork",npc)
        self.assertIn("RegimeEncounter(ReactiveEvent,CurrentWeather,Danger,Regime)",mode)
        self.assertIn("RecordedEnding(Hero->RecordedChronicleEnding",mode)

    def test_recorded_ending_drives_bounded_npc_aftermath(self):
        policy=(SRC/"MoonfallChronicle.h").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        self.assertIn("ResidentAftermathLines[3][4]",policy)
        self.assertIn("index>=0&&index<4&&RecordedEnding(ending,discovered,defeated)",policy)
        mood=npc.split("EMoonfallNpcMood AMoonfallWorldNPC::GetEmotionalState(",1)[1].split("bool AMoonfallWorldNPC::TryTalk(",1)[0]
        self.assertIn("ResolvedMood==Mood::Calm",mood)
        self.assertIn("!ActorHasTag(FName(TEXT(\"MoonfallIslandPreview\")))",mood)
        self.assertIn("MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding",mood)
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1]
        aftermath=talk.split("// Public aftermath",1)[1].split("// Alignment acknowledgement",1)[0]
        self.assertIn("!bMemorySpoken&&!bWarningSpoken&&!bAmbientVisitor",aftermath)
        self.assertIn("Disposition!=TEXT(\"Hostile\")",aftermath)
        self.assertIn("ResidentAftermathLine(Hero->RecordedChronicleEnding",aftermath)
        self.assertIn("bMemorySpoken=true",aftermath)
        for forbidden in ("SaveWorldProgress(", "RewardResidentTrust(", "SetTimer(", "TakeDamage("):
            self.assertNotIn(forbidden,aftermath)

    def test_regional_aftermath_is_historical_and_gated(self):
        policy=(SRC/"MoonfallChronicle.h").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        self.assertIn("RegionalAftermath[3][5]",policy)
        self.assertIn("zone<0||zone>=ActCount||!RecordedEnding(ending,discovered,defeated)",policy)
        self.assertIn("AllRegionalAftermathPresent()",policy)
        self.assertIn("Selected>=0&&Selected<5&&ChapterIndex==6&&ChronicleBeat",hud)
        self.assertIn("RecordedRegionalAftermath(Selected,Hero->RecordedChronicleEnding,ChronicleDiscovered,ChronicleDefeated)",hud)
        self.assertIn("RecordedEnding(Hero->RecordedChronicleEnding,ChronicleDiscovered,ChronicleDefeated)",hud)

    def test_morality_epilogue_commits_once_and_preserves_legacy_saves(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        policy=(SRC/"MoonfallChronicle.h").read_text()
        self.assertIn("int32 RecordedChronicleEnding=0",save)
        self.assertIn("EndingForAlignment(int score)",policy)
        self.assertIn("discovered==ValidDungeonBits&&defeated==ValidDungeonBits",policy)
        self.assertIn("ValidEnding(Save->RecordedChronicleEnding",hero)
        self.assertIn("RecordedChronicleEnding=Save->RecordedChronicleEnding",hero)
        victory=hero.split("bool AMoonfallHeroPawn::MarkDungeonBossDefeated(",1)[1].split("bool AMoonfallHeroPawn::HasDiscoveredDungeon(",1)[0]
        self.assertIn("if(bCompletesWorld&&RecordedChronicleEnding==0)",victory)
        self.assertLess(victory.index("EndingForAlignment(MoralityAlignment)"),victory.index("if (!SaveWorldProgress())"))
        self.assertIn("RecordedChronicleEnding=PreviousEnding",victory)
        self.assertIn("Selected==5&&ChapterIndex==6&&ChronicleBeat",hud)
        self.assertIn("RecordedEnding(Hero->RecordedChronicleEnding,ChronicleDiscovered,ChronicleDefeated)",hud)

    def test_ascension_controller_and_bounded_presentation(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        header=(SRC/"MoonfallHeroPawn.h").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        press=hero.split("void AMoonfallHeroPawn::ControllerMoralityPowerPressed()",1)[1].split("float AMoonfallHeroPawn::GetAscensionCooldownRemaining()",1)[0]
        self.assertIn("if(bInventoryOpen){TriggerRacePower();return;}",press)
        self.assertIn("if(MoonfallWorldPolicy::IsAscensionHold(Held))ActivateMoralityAscension();",press)
        self.assertIn("else ActivateRacePower();",press)
        self.assertIn("Held>10.0",press)
        self.assertIn("AscensionHoldSeconds=0.65",policy)
        self.assertIn("AscensionPresentationSeconds=1.2f",policy)
        self.assertIn("AscensionEnvelope(AscensionAge,bReduceMotion)",hero)
        self.assertIn("bAscensionPoseApplied=AscensionCue>0.f",hero)
        self.assertIn("AscensionImpactSystems.Num()!=3",hero)
        self.assertIn("TryPlayBoundedSpellFX(AscensionImpactSystems[Index].Get()",hero)
        self.assertIn("TArray<TObjectPtr<UNiagaraSystem>> AscensionImpactSystems",header)
        self.assertNotIn("SetTimer",press)

    def test_ascension_cooldown_persistence_and_transaction_order(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        save=(SRC/"MoonfallPersistentSave.h").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        self.assertIn("int64 AscensionReadyUtc=0",save)
        self.assertIn("Save->AscensionReadyUtc=AscensionWait>0.f",hero)
        self.assertIn("AscensionRemainingSeconds(Save->AscensionReadyUtc,NowUtc)",hero)
        self.assertIn("if(now<0||deadline<=now)return 0",policy)
        self.assertIn("deadline-now>60?60:deadline-now",policy)
        power=hero.split("bool AMoonfallHeroPawn::ActivateMoralityAscension()",1)[1].split("bool AMoonfallHeroPawn::ActivateRacePower()",1)[0]
        self.assertLess(power.index("Mana-=AscensionManaCost"),power.index("if(!SaveWorldProgress())"))
        self.assertLess(power.index("if(!SaveWorldProgress())"),power.index("Enemy->TakeSpellDamage"))
        self.assertIn("Mana=PreviousMana;Health=PreviousHealth;Stamina=PreviousStamina;AscensionReadyAt=PreviousReady",power)
        self.assertIn("ContactStillLocal(FVector::DistSquared(Origin,GetActorLocation()))",power)
        self.assertIn("Enemy->GetWorld()!=GetWorld()",power)
        self.assertEqual(power.count('Enemy->ActorHasTag(FName(TEXT("MoonfallSanctuaryPractice")))'),2)
        self.assertEqual(power.count('Enemy->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))'),2)

    def test_ascensions_are_bounded_and_share_one_cooldown(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        power=hero.split("bool AMoonfallHeroPawn::ActivateMoralityAscension()",1)[1].split("bool AMoonfallHeroPawn::ActivateRacePower()",1)[0]
        for token in ("HasAuthority()","IsCompanionPartyRestoreReady()","bResolvingCombatAction","bResidentContextOpen","Profile.Path==AscensionPath::Locked","Now<AscensionReadyAt","TInlineAllocator<5>","Cast<AMoonfallEnemy>","Contacts.Num()<Profile.Cap","LineTraceSingleByChannel","Contacts.IsEmpty()","Mana-=AscensionManaCost","AscensionReadyAt=Now+AscensionCooldown","Enemy->TakeSpellDamage","!bReduceMotion"):
            self.assertIn(token,power)
        self.assertLess(power.index("Contacts.IsEmpty()"),power.index("Mana-=AscensionManaCost"))
        self.assertLess(power.index("AscensionReadyAt=Now+AscensionCooldown"),power.index("Enemy->TakeSpellDamage"))
        for forbidden in ("CommitResidentCombatDamage","ResolvedMoralityChoices.Add","SpawnActor","SetTimer","TActorIterator"):
            self.assertNotIn(forbidden,power)
        self.assertIn("AscensionCooldown=60.f",policy)
        self.assertIn("AscensionManaCost=35.f",policy)
        self.assertIn("GetAscensionCooldownRemaining()",hud)

    def test_alignment_path_objectives_preserve_existing_quest_slots(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        journal=(SRC/"MoonfallQuestJournal.h").read_text()
        self.assertIn("PathStart=ResidentCount+MoonfallWorldQuest::GoalCount",journal)
        self.assertIn("DiplomacyStart=PathStart+PathCount",journal)
        self.assertIn("EntryCount=DiplomacyStart+DiplomacyCount",journal)
        progress=hero.split("int32 AMoonfallHeroPawn::GetMoralityPathQuestProgress(",1)[1].split("MoonfallQuestJournal::FMask AMoonfallHeroPawn::GetActiveQuestMask()",1)[0]
        for token in ("IsCompanionPartyRestoreReady()","J::Residents","ResolvedMoralityChoices.Find","GetResidentQuestState(Key.Resident)==2","J::PathTarget(Path)"):
            self.assertIn(token,progress)
        for forbidden in ("SaveWorldProgress","ResolvedMoralityChoices.Add","TActorIterator","MoralityAlignment="):
            self.assertNotIn(forbidden,progress)
        self.assertIn("W::MaxVisible-ResidentSlots-(bTrackPath?1:0)-(bTrackDiplomatic?1:0)",hero)
        self.assertIn("J::ResidentTrackingSlots(C,bLocalGoal)",hero)
        self.assertIn("ResidentSlots+LocalReserve<J::MaxTracked",hero)
        self.assertIn("J::ResidentTrackingSlots(Contracts,bLocalGoal)",hud)
        self.assertIn("Contracts.TrackedCount+LocalReserve<J::MaxTracked",hud)
        self.assertIn("ManualQuestMask&GetActiveQuestMask()",hero)
        self.assertIn("for(int Id=0;Id<J::PathStart;++Id)",hud)
        self.assertIn("else if(Id>=J::PathStart&&Id<J::DiplomacyStart)",hud)
        self.assertIn("Goals.Indices[Row-Contracts.TrackedCount-(bTrackPath?1:0)-(bTrackDiplomatic?1:0)]",hud)
        self.assertIn("Mask.Has(J::PathStart+Path)",hud)
        self.assertIn("Mask.Has(J::DiplomacyStart+Diplomatic)",hud)
        self.assertIn("if(bTrackDiplomatic)Mask.Add(J::DiplomacyStart+Diplomatic)",hero)

    def test_waystation_architecture_and_authored_moral_roles(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        arena=(SRC/"MoonfallArena.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        offer=hero.split("bool AMoonfallHeroPawn::CanOfferResidentMoralChoice()",1)[1].split("bool AMoonfallHeroPawn::ChooseResidentMoralOutcome(",1)[0]
        for role in ("Citizen","Scholar","Elder","Scout"):
            self.assertIn('Role!=FName(TEXT("'+role+'"))',offer)
        self.assertIn("SupportsResidentContract(Resident->ResidentId)",offer)
        visual=arena.split("void AMoonfallArena::UpdateWaystationWelfare(",1)[1].split("\n}",1)[0]
        for token in ("GetInstanceCount()!=24","Zone<6","Zone*4","WelfarePillarScale(Welfare)","UpdateInstanceTransform","AppliedWaystationWelfare[Zone]==Tier","GetSettlementWelfareScore","WaystationWelfareSigns[Zone]","2400.f"):
            self.assertIn(token,visual)
        for forbidden in ("SpawnActor","NewObject","SetTimer","SaveWorldProgress","RegionalWaystationFloors"):
            self.assertNotIn(forbidden,visual)
        self.assertIn("LivingArena->UpdateWaystationWelfare(Hero)",mode)

    def test_waystation_supply_sign_refresh_does_not_rebuild_geometry(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        header=(SRC/"MoonfallArena.h").read_text()
        visual=arena.split("void AMoonfallArena::UpdateWaystationWelfare(",1)[1].split("\n}",1)[0]
        self.assertIn("AppliedWaystationSupply[6]",header)
        self.assertIn("for(int32& Tier:AppliedWaystationSupply)Tier=INDEX_NONE;",arena)
        self.assertIn("if(bGeometryCurrent&&AppliedWaystationSupply[Zone]==SupplyTier&&AppliedWaystationHouseholds[Zone]==Households&&AppliedWaystationCivicReserves[Zone]==CivicReserves)continue;",visual)
        self.assertIn("AppliedWaystationCivicReserves[6]",header)
        self.assertIn("for(int32& Reserves:AppliedWaystationCivicReserves)Reserves=INDEX_NONE;",arena)
        self.assertIn("GetRegionalCivicReserves(Zone)",visual)
        self.assertIn("GetCivicTerritoryHealth(Zone)",visual)
        self.assertIn("RESERVES %d/100",visual)
        self.assertIn("AppliedWaystationCivicReserves[Zone]=CivicReserves;",visual)
        geometry=visual.split("if(!bGeometryCurrent){",1)[1].split("// A supply-only change",1)[0]
        sign=visual.split("// A supply-only change",1)[1]
        self.assertIn("UpdateInstanceTransform",geometry)
        self.assertIn("AppliedWaystationSupply[Zone]=INDEX_NONE;",geometry)
        self.assertNotIn("UpdateInstanceTransform",sign)
        self.assertIn("MarketSupply(Zone,Government",visual)
        self.assertIn("Government?Hero->RegionalTreatyMask:0",visual)
        for state in ("SCARCE","CRITICAL","LINKED","STOCK OK"):
            self.assertIn(state,sign)
        self.assertLess(sign.index("SetTextRenderColor"),sign.index("AppliedWaystationSupply[Zone]=SupplyTier"))

    def test_local_welfare_presentation_reuses_existing_resident_budget(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        refresh=npc.split("void AMoonfallWorldNPC::RefreshLocalWelfare(",1)[1].split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[0]
        for token in ("NextLocalWelfareRefreshAt=Now+5.f","LocalWelfareScore=ResolveSettlementWelfare(Hero)","Environment.SettlementWelfare","NM_DedicatedServer","EMoonfallRigVisualTier::Minimal"):
            self.assertIn(token,refresh)
        for forbidden in ("SetTimer","SpawnActor","SaveWorldProgress","TActorIterator"):
            self.assertNotIn(forbidden,refresh)
        self.assertLess(mode.index("NPC->RefreshLocalWelfare(Hero,Now)"),mode.index("NPC->AdvanceLivingRoutine(Now,HeroLocation,"))
        self.assertIn("WelfareForDeeds(LocalWelfareScore)==MoonfallWorldPolicy::SettlementWelfare::Distressed",npc)
        self.assertIn("WelfareForDeeds(LocalWelfareScore)==MoonfallWorldPolicy::SettlementWelfare::Thriving",npc)
        self.assertIn("WelfareForDeeds(Resident->LocalWelfareScore)",hud)
        self.assertIn("!Hero->bResidentCompanionMenu&&DisplayContext==ContextStatus",hud)

    def test_local_settlement_welfare_uses_saved_deeds_only(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        welfare=hero.split("int32 AMoonfallHeroPawn::GetSettlementWelfareScore(",1)[1].split("int32 AMoonfallHeroPawn::GetResidentBond(",1)[0]
        for token in ("MoonfallQuestJournal::Residents","Entry.Location","GetResidentDialogueOutcome(Id)","HasResidentContractMemory(Id)","FNAME_Find"):
            self.assertIn(token,welfare)
        for forbidden in ("SaveWorldProgress","MoralityAlignment","FactionReputation","ResolvedMoralityChoices.Add","TActorIterator"):
            self.assertNotIn(forbidden,welfare)
        resolver=npc.split("int32 AMoonfallWorldNPC::ResolveSettlementWelfare(",1)[1].split("void AMoonfallWorldNPC::RefreshLocalWelfare",1)[0]
        self.assertIn("Hero->GetSettlementWelfareScore(ResidentId)",resolver)
        self.assertIn("MoonfallChronicle::RecordedEnding(",resolver)
        self.assertLess(resolver.index("MoonfallChronicle::RecordedEnding("),resolver.index("Hero->GetRegionalPoliticalWelfare("))
        self.assertIn("MoonfallSettlementMood::CombinedScore(Local,Political)",resolver)
        for forbidden in ("SaveWorldProgress","TActorIterator","MoralityAlignment","FactionReputation"):
            self.assertNotIn(forbidden,resolver)
        self.assertIn("WelfareForDeeds(ResolveSettlementWelfare(Hero))",npc)
        for tier in ("Distressed","Strained","Recovering","Thriving"):
            self.assertIn("SettlementWelfare::"+tier,npc)

    def test_moral_news_is_relayed_only_after_a_committed_choice(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        society=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        choice=hero.split("bool AMoonfallHeroPawn::ChooseResidentMoralOutcome(",1)[1].split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[0]
        self.assertLess(choice.index("if(!SaveWorldProgress())"),choice.index("Society->PublishObservation"))
        self.assertIn("if(Weight!=0)",choice)
        self.assertIn("Resident->GetActorLocation(),false,600.f",choice)
        read=society.split("bool UMoonfallLivingWorldSubsystem::GetRelayedMoralNews(",1)[1].split("bool UMoonfallLivingWorldSubsystem::GetNearbyCombatReport(",1)[0]
        for token in ("R.bCrime","R.bDirectWitness","R.bWitnessReport","R.Hops<1","R.Hops>3","R.Confidence<40","R.ExpiresAt<=Time","MoralAid_","MoralThreat_"):
            self.assertIn(token,read)
        self.assertIn("Hero->GetResidentDialogueOutcome(News.Origin)",npc)
        self.assertIn("!bMemorySpoken&&!bWarningSpoken",npc)
        self.assertNotIn("SaveWorldProgress",read)
        share=society.split("bool UMoonfallLivingWorldSubsystem::ShareUsefulRumor(",1)[1].split("void UMoonfallLivingWorldSubsystem::CreditUsefulNews(",1)[0]
        self.assertIn('!BestId.ToString().StartsWith(TEXT("MoralAid_"))',share)
        self.assertIn('!BestId.ToString().StartsWith(TEXT("MoralThreat_"))',share)

    def test_personal_moral_memory_reads_only_committed_resident_history(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        memory=hero.split("int32 AMoonfallHeroPawn::GetResidentDialogueOutcome(",1)[1].split("bool AMoonfallHeroPawn::IsResidentDeathRecorded(",1)[0]
        self.assertEqual(memory.count("ResolvedMoralityChoices.Find(Key)"),2)
        self.assertEqual(memory.count("FNAME_Find"),2)
        self.assertIn("GetResidentQuestState(ResidentId)==2",memory)
        self.assertNotIn("SaveWorldProgress",memory)
        self.assertNotIn("ResolvedMoralityChoices.Add",memory)
        mood=npc.split("EMoonfallNpcMood AMoonfallWorldNPC::GetEmotionalState(",1)[1].split("bool AMoonfallWorldNPC::TryTalk(",1)[0]
        self.assertLess(mood.index("ResolveMood("),mood.index("ApplyResidentMemoryMood("))
        self.assertLess(mood.index("ApplyResidentMemoryMood("),mood.index("ApplyMoralityMood("))
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1]
        self.assertIn("ThreatenedButHelped",talk)
        self.assertIn("!bMemorySpoken&&!bWarningSpoken",talk)
        self.assertIn('!bWarningSpoken&&!bAmbientVisitor&&Disposition!=TEXT("Hostile")',talk)

    def test_seraph_visuals_use_existing_bounded_runtime_and_morality_ui(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        visual=hero.split("void AMoonfallHeroPawn::RefreshMoralityAdornments()",1)[1].split("void AMoonfallHeroPawn::RefreshImmersionVisual",1)[0]
        for token in ("SeraphVisuals(MoralityAlignment,bCombat,bFinisher,bReduceMotion)", "MoralityAdornmentPieces.Num()==(bCrown?18:12)", "Index<12", "Seraph.WingSpread", "Seraph.CrownIntensity", "GetRelativeTransform().Equals"):
            self.assertIn(token,visual)
        self.assertIn('TEXT("Morality.SeraphEyes")',hero)
        self.assertIn('TEXT("Morality.SeraphRunes")',hero)
        self.assertIn("NextAlignmentMilestone(Alignment)",hud)
        self.assertIn("PreviewAlignmentTransition(Current,After)",hud)
        for token in ("Transition.WingsLost","Transition.CrownLost","Transition.WingsGained","Transition.CrownGained","MoralityRankLabel(RankForAlignment(After))"):
            self.assertIn(token,hud)
        for token in ("SeraphFinisherEnvelope(FinisherAge,bReduceMotion)","NextMoralityAdornmentRepairAt=RepairNow+2.0","bStageChanged||bDamagedLayout","SeraphFeatherMesh","SeraphCrownSpireMesh","SeraphCrownFireSystem","GetAsset()!=SelectedFire"):
            self.assertIn(token,visual)
        self.assertNotIn("SetTimer(",visual)
        self.assertNotIn("SetSkeletalMesh",visual)

    def test_resident_moral_dialogue_saves_cost_and_choice_together(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        choice=hero.split("bool AMoonfallHeroPawn::ChooseResidentMoralOutcome(",1)[1].split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[0]
        self.assertIn("ValidResidentMoralDecision(Choice)",choice)
        self.assertIn("Salvage<Decision.Cost",choice)
        self.assertIn("Salvage-=Decision.Cost;",choice)
        self.assertLess(choice.index("ResolvedMoralityChoices.Add"),choice.index("if(!SaveWorldProgress())"))
        self.assertIn("MoralityAlignment=Before;Salvage=BeforeSalvage;ResolvedMoralityChoices.Remove",choice)
        self.assertIn("if(bHadBond)ResidentBonds.Add(Id,BeforeBond);else ResidentBonds.Remove(Id);",choice)
        self.assertIn("if(bResidentMoralMenu)return MoonfallWorldPolicy::ResidentMoralDecisionCount+1;",hero)
        self.assertIn("ResidentMoralDecisionFor(Row)",hud)
        self.assertIn("AlignmentAfterChoice(Current,Decision.Outcome,true,false)-Current",hud)
        self.assertIn("ResidentMoralBondAfter(Bond,Row)-Bond",hud)
        self.assertIn("ResidentMoralFactionAfter(Rep,Row)-Rep",hud)
        self.assertIn("if(bHadRep)FactionReputation.Add(Faction,BeforeRep);else FactionReputation.Remove(Faction);",choice)
        self.assertLess(choice.index("FactionReputation.Add(Faction,NextRep)"),choice.index("if(!SaveWorldProgress())"))
        self.assertIn("Hero->Salvage<Decision.Cost",hud)
        self.assertIn("AppliedDelta=MoralityAlignment-MoonfallWorldPolicy::ClampAlignment(Before)",choice)
        self.assertLess(choice.index("if(!SaveWorldProgress())"),choice.index("AppliedDelta="))
        self.assertIn("ResolvedMoralityChoices.Contains(DecisionId)",hero)
        self.assertIn("bResidentMoralMenu=false;",hero)

    def test_moral_dialogue_displays_absolute_morality_and_trust(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        header=hud.split("// Keep absolute values visible in both the choice list and confirmation.",1)[1].split("// Story-only, designer-placed residents",1)[0]
        moral=header.split("if(Hero->bResidentMoralMenu){",1)[1].split("} else if",1)[0]
        self.assertIn('TEXT("Morality %+d | Trust %+d")',moral)
        self.assertIn("MoonfallWorldPolicy::ClampAlignment(Hero->GetMoralityAlignment())",moral)
        self.assertIn("Hero->GetResidentBond(Resident->ResidentId)",moral)
        self.assertNotIn("PendingResidentMoralChoice",moral)
        self.assertNotIn("SaveWorldProgress",moral)
        self.assertIn("Resident->GetSocialDisposition(Hero)",header)
        self.assertIn("ResidentMoralBondAfter(Bond,Row)-Bond",hud)
        self.assertIn("MoralReview=Names[Pending]",hud)

    def test_moral_review_requires_deliberate_confirmation_and_cancel_is_default(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        header=(SRC/"MoonfallHeroPawn.h").read_text()
        action=hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[1].split("if(bResidentVaultMenu)",1)[0]
        self.assertIn("PendingResidentMoralChoice=INDEX_NONE",header)
        self.assertIn("PendingResidentMoralChoice!=Choice",hero)
        self.assertIn("if(bResidentMoralMenu&&PendingResidentMoralChoice!=INDEX_NONE)return 2;",hero)
        self.assertIn("PendingResidentMoralChoice=Choice;ResidentContextSelection=1;",action)
        self.assertIn("ChooseResidentMoralOutcome(PendingResidentMoralChoice)",action)
        self.assertIn("if(Choice!=0)return false;",action)
        self.assertLess(action.index("PendingResidentMoralChoice=INDEX_NONE;"),action.index("ChooseResidentMoralOutcome("))
        self.assertNotIn("SaveWorldProgress(",action)
        self.assertEqual(hero.count("PendingResidentMoralChoice=INDEX_NONE; bResidentContextOpen = true;"),2)
        self.assertIn("bResidentMoralMenu=false;PendingResidentMoralChoice=INDEX_NONE;\n FocusedResident.Reset();",hero)
        self.assertIn("Confirm permanent decision",hud)
        self.assertIn("Return to choices",hud)
        self.assertIn("MoralReview=Names[Pending]",hud)
        self.assertIn("This decision is permanent",hud)

    def test_morality_is_persistent_and_quest_reward_is_transactional(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        schema=(SRC/"MoonfallPersistentSave.h").read_text()
        self.assertIn("UPROPERTY() int32 MoralityAlignment=0;",schema)
        self.assertIn("Save->MoralityAlignment=MoralityAlignment;",hero)
        self.assertIn("MoralityAlignment=Save->MoralityAlignment;",hero)
        self.assertIn("Save->MoralityAlignment!=MoonfallWorldPolicy::ClampAlignment(Save->MoralityAlignment)",hero)
        quest=hero.split("bool AMoonfallHeroPawn::CompleteResidentQuest(",1)[1]
        self.assertLess(quest.index("GetResidentQuestState(Resident->ResidentId) != 1"),quest.index("AlignmentAfterChoice(PreviousAlignment,MoonfallWorldPolicy::MoralityChoice::HelpResident,true,false)"))
        self.assertLess(quest.index("AlignmentAfterChoice(PreviousAlignment,MoonfallWorldPolicy::MoralityChoice::HelpResident,true,false)"),quest.index("if (!SaveWorldProgress())"))
        self.assertLess(quest.index("if (!SaveWorldProgress())"),quest.index("MoralityAlignment=PreviousAlignment;"))
        self.assertIn("Save->ResolvedMoralityChoices=ResolvedMoralityChoices;",hero)
        self.assertIn("ResolvedMoralityChoices=Save->ResolvedMoralityChoices;",hero)
        self.assertIn("UPROPERTY() TMap<FName,int32> ResolvedMoralityChoices;",schema)
        self.assertLess(quest.index("ResolvedMoralityChoices.Contains(DecisionId)"),quest.index("ResolvedMoralityChoices.Add(DecisionId"))
        self.assertLess(quest.index("ResolvedMoralityChoices.Add(DecisionId"),quest.index("if (!SaveWorldProgress())"))
        self.assertLess(quest.index("if (!SaveWorldProgress())"),quest.index("ResolvedMoralityChoices.Remove(DecisionId)"))


    def test_resident_combat_protection_uses_full_quest_catalog(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        header=(SRC/"MoonfallWorldNPC.h").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        protection=npc.split("bool AMoonfallWorldNPC::IsProtectedResident() const",1)[1].split("void AMoonfallWorldNPC::BeginPlay",1)[0]
        self.assertIn("MoonfallQuestJournal::Residents",protection)
        self.assertIn('SocialRole==FName(TEXT("Merchant"))',protection)
        self.assertIn("bEssentialQuestGiver",protection)
        for role in ("Blacksmith", "Innkeeper", "QuestGiver"):
            self.assertIn(f'SocialRole==FName(TEXT("{role}"))',protection)
        self.assertNotIn('SocialRole==FName(TEXT("Guard"))',protection)
        damage=protection.split("float AMoonfallWorldNPC::TakeDamage",1)[1]
        self.assertIn("virtual float TakeDamage(",header)
        self.assertIn("if(IsProtectedResident())return 0.f;",damage)
        self.assertIn("return Super::TakeDamage(DamageAmount,DamageEvent,EventInstigator,DamageCauser);",damage)
        self.assertLess(damage.index("if(IsProtectedResident())"),damage.index("Super::TakeDamage("))
        self.assertIn("bool bEssentialQuestGiver=false;",header)
        self.assertNotIn("GetResidentQuestState",protection)
        self.assertIn("static_assert(AlignmentAfterResidentKill(-990,true,false,false,25)==-1000",policy)

    def test_attackable_supply_caravans_do_not_remove_essential_protection(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        protection=npc.split("bool AMoonfallWorldNPC::IsProtectedResident() const",1)[1].split("float AMoonfallWorldNPC::TakeDamage",1)[0]
        self.assertIn("bAmbientVisitor&&bSupplyCaravan&&ResidentId.IsNone()",protection)
        self.assertIn('SocialRole==FName(TEXT("Merchant"))&&!bAttackableCaravan',protection)
        for guard in ("bQuestContract","bEssentialQuestGiver",'TEXT("QuestGiver")','TEXT("Blacksmith")','TEXT("Innkeeper")'):
            self.assertIn(guard,protection)
        self.assertIn("if(bAmbientVisitor&&bSupplyCaravan&&bCaravanRaided)return false;",npc)
        raid=mode.split("void AMoonfallUnrealGameMode::NotifySupplyCaravanHit(",1)[1].split("bool AMoonfallUnrealGameMode::CanOfferSupplyEscort",1)[0]
        for guard in ("ActiveAmbientEncounter.Get()!=Trader","!Trader->bAmbientVisitor","!Trader->bSupplyCaravan","Trader->bCaravanRaided)return;"):
            self.assertLess(raid.index(guard),raid.index("Trader->bCaravanRaided=true;"))
        self.assertLess(raid.index("Trader->bCaravanRaided=true;"),raid.index("ClampPressure("))
        self.assertIn("ActiveSupplyRegion<DungeonZoneCount",raid)
        self.assertIn("ActiveSupplyRegion=INDEX_NONE",raid)
        self.assertIn("SupplyEscortOwner.Reset();SupplyEscortNearbySteps=0;SupplyEscortTotalSteps=0;",raid)
        self.assertNotIn("AwardSupplyEscortCoins(",raid)
        self.assertIn("if(Visitor->bSupplyCaravan&&Visitor->bCaravanRaided)return FString();",mode)
        self.assertNotIn("CARAVAN ATTACKED | DELIVERY CANCELLED",mode)
        self.assertLess(mode.index("Trader->bSupplyCaravan=true;"),mode.index("ActiveSupplyRegion=Region;"))
        hit=hero.split("float AMoonfallHeroPawn::CommitResidentCombatDamage(",1)[1].split("void AMoonfallHeroPawn::ResolveResidentMeleeHit",1)[0]
        self.assertLess(hit.index("if(!SaveWorldProgress())"),hit.index("Mode->NotifySupplyCaravanHit(this,Resident)"))
        self.assertLess(hit.index("Resident->ResidentCombatHealth=After;"),hit.index("Mode->NotifySupplyCaravanHit(this,Resident)"))
        self.assertLess(hit.index("Mode->NotifySupplyCaravanHit(this,Resident)"),hit.index("Mode->PublishResidentKillWitnesses(this,Resident)"))

    def test_caravan_raid_rewards_commit_atomically_with_resident_death(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        hit=hero.split("float AMoonfallHeroPawn::CommitResidentCombatDamage(",1)[1].split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[0]
        self.assertIn("bCaravanLoot=Resident->bAmbientVisitor&&Resident->bSupplyCaravan&&Resident->ResidentId.IsNone()",hit)
        for token in ("TGuardValue<bool> TransactionGuard","WalletCopper+=MoonfallMoney::BoundedRewardCredit(200,WalletCopper)",
                      "PreviousDrops<512","RollEquipmentCode(false,false)","ValidMoonfallItemCode(Code)",
                      "PendingWorldLoot.Add(CaravanDrop)"):
            self.assertLess(hit.index(token),hit.index("if(!SaveWorldProgress())"))
        rollback=hit.split("if(!SaveWorldProgress())",1)[1].split("Resident->bResidentDefeated=true",1)[0]
        for token in ("MoralityAlignment=PreviousAlignment","WalletCopper=PreviousWallet",
                      "PendingWorldLoot.SetNum(PreviousDrops)","return 0.f;"):
            self.assertIn(token,rollback)
        self.assertLess(hit.index("Resident->bResidentDefeated=true"),hit.index("SpawnActor<AMoonfallGroundLoot>"))
        self.assertLess(hit.index("SetPersistentDropId(CaravanDrop.DropId)"),hit.index("InitializeLoot(CaravanDrop.ItemCode)"))
        self.assertNotIn("SpawnGroundEquipmentDrop(",hit)
        self.assertNotIn("AwardEquipmentDrop(",hit)
        self.assertEqual(hit.count("SaveWorldProgress()"),1)
        self.assertIn("bFirstCaravanAttack=bCaravanLoot&&!Resident->bCaravanRaided",hit)
        self.assertIn("if(bWouldKill||bFirstCaravanAttack)",hit)
        self.assertLess(hit.index("if(bFirstCaravanAttack)MoralityAlignment=MoonfallWorldPolicy::AlignmentAfterDeed(MoralityAlignment,-10,true)"),hit.index("if(!SaveWorldProgress())"))
        self.assertIn("if(bWouldKill&&bCaravanLoot)",hit)
        self.assertLess(hit.index("if(!SaveWorldProgress())"),hit.index("Resident->bCaravanRaided=true;"))
        self.assertIn("if(bWouldKill)Resident->bResidentDefeated=true;",hit)

    def test_raided_caravan_retreat_uses_existing_bounded_pulse(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallSupplyEscortPolicy.h").read_text()
        retreat=mode.split("// A surviving raided trader retreats",1)[1].split("if(SupplyEscortOwner.IsValid())",1)[0]
        for token in ("Trader->bAmbientVisitor","Trader->bSupplyCaravan","Trader->bCaravanRaided",
                      "Trader->GetResidentCombatHealth()>0.f","MoonfallSupplyEscort::ShouldRetreat(",
                      "MoonfallSupplyEscort::RetreatGoal(","FVector(Goal.X,Goal.Y,Position.Z),Now,25.f,100.f",
                      "RoadStallCount(ActiveSupplyStalls,bEscapedStep,false)",
                      "ActiveAmbientEncounter.Get()!=Trader"):
            self.assertIn(token,retreat)
        for token in ("Live(Now,Expiry)","DistanceSq<1000.0*1000.0","std::abs(Height)<=150.0"):
            self.assertIn(token,policy)
        self.assertEqual(retreat.count("AdvanceFollowerToward("),1)
        self.assertIn("RegionMin,RegionMin+6750.0,ActiveSupplyStalls",retreat)
        self.assertIn("std::hypot(GX-HeroX,GY-HeroY)>Distance+1.0",policy)
        for forbidden in ("SpawnActor","SetTimer","ActiveAmbientExpiresAt=","AwardSupplyEscortCoins("):
            self.assertNotIn(forbidden,retreat)
        self.assertNotIn("CARAVAN ATTACKED | TRADER FLEEING",mode)

    def test_resident_offensive_spells_share_atomic_damage_and_preserve_cast_cost(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        cast=hero.split("bool AMoonfallHeroPawn::TryCast(",1)[1].split("bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact(",1)[0]
        resident=cast.split("if(AMoonfallWorldNPC* Resident=Cast<AMoonfallWorldNPC>(Hit.GetActor()))",1)[1].split("}else{",1)[0]
        self.assertLess(cast.index("if (School != 3)"),cast.index("CommitResidentCombatDamage("))
        self.assertLess(cast.index("LineTraceSingleByChannel("),cast.index("CommitResidentCombatDamage("))
        self.assertLess(cast.index("if(Applied<=0.f)return false;"),cast.index("Mana -= Costs[School] * Multiplier;"))
        self.assertIn("ResolvedImpactDamage=Applied;",resident)
        self.assertIn("bResolvedKill=bResidentKill;",resident)
        self.assertNotIn("AwardConfirmedSkillMastery",resident)
        self.assertNotIn("ConfirmedLeechDamage =",resident)
        self.assertEqual(cast.count("OnSpellImpact("),1)
        primary,splash=cast.split("// Secondary damage is resolved only after a paid, confirmed primary hit.",1)
        self.assertEqual(primary.count("LineTraceSingleByChannel("),1)
        self.assertEqual(splash.count("LineTraceSingleByChannel("),1)
        self.assertIn("if(AppliedCount>=SplashPolicy.Cap)break;",splash)
        self.assertIn("&&Block.GetActor()!=Extra)continue;",splash)
        self.assertIn("if(ConfirmedLeechDamage>0.f&&FMath::IsFinite(SplashBase)&&SplashBase>0.f)",splash)
        self.assertNotIn("CommitResidentCombatDamage(",splash)
        self.assertLess(splash.index("&&Block.GetActor()!=Extra)continue;"),splash.index("Extra->TakeSpellDamage(Damage)"))

    def test_spell_splash_revalidates_encounter_and_only_counts_valid_damage(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        cast=hero.split("bool AMoonfallHeroPawn::TryCast(",1)[1].split(
            "bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact(",1)[0]
        self.assertIn("!HasAuthority() || !GetWorld() || GetWorld()->IsPaused()",cast)
        self.assertIn("!Enemy->HasLiveEncounterParent()",cast)
        self.assertIn("MoonfallSpellBook::SameSplashEncounter(",cast)
        self.assertIn("SplashEncounterOwner=Enemy->GetOwner()",cast)
        self.assertEqual(cast.count("!ValidSplashTarget(Extra)"),2)
        self.assertIn("!Extra->HasLiveEncounterParent()",cast)
        splash=cast.split("// Secondary damage is resolved only after a paid, confirmed primary hit.",1)[1]
        self.assertNotIn("SplashScale(School,AppliedCount++)",splash)
        self.assertLess(splash.index("if(FMath::IsFinite(Damage)&&Damage>0.f)"),splash.index("++AppliedCount"))
        self.assertLess(splash.index("++AppliedCount"),splash.index("Extra->TakeSpellDamage(Damage)"))

    def test_resident_melee_uses_protection_and_commits_morality_before_death(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        hit=hero.split("float AMoonfallHeroPawn::CommitResidentCombatDamage(",1)[1].split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[0]
        melee=hero.split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[1].split("void AMoonfallHeroPawn::MeleeAttack()",1)[0]
        self.assertEqual(melee.count("OnMeleeImpact("),1)
        self.assertIn("ResolveResidentMeleeHit(Resident,Attack.DamageScale,Hit.ImpactPoint);",hero)
        self.assertLess(melee.index("CommitResidentCombatDamage("),melee.index("OnMeleeSwing(Angle,Applied>0.f);"))
        self.assertNotIn("Resident->",melee.split("OnMeleeSwing(Angle,Applied>0.f);",1)[1])
        self.assertIn("Resident->IsProtectedResident()",hit)
        self.assertIn("Resident->bResidentDefeated",hit)
        self.assertIn("PreviousAlignment,true,false,false,25",hit)
        self.assertIn("MoralityAlignment=PreviousAlignment;",hit)
        self.assertLess(hit.index("if(!SaveWorldProgress())"),hit.index("Resident->bResidentDefeated=true"))
        self.assertLess(hit.index("Resident->bResidentDefeated=true"),hit.index("Resident->Destroy()"))
        self.assertNotIn("AwardConfirmedSkillMastery",hit)
        self.assertNotIn("TakeMeleeDamage",hit)
        self.assertIn("if (bResidentDefeated || !IsValid(Hero)",npc)

    def test_resident_death_ledger_is_atomic_and_reconciled_before_routines(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        query=hero.split("bool AMoonfallHeroPawn::IsResidentDeathRecorded(",1)[1].split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[0]
        for token in ("IsCompanionPartyRestoreReady()", "Resident->bAmbientVisitor",
                      "Resident->IsProtectedResident()", "ResidentDeath.%s",
                      "ResolvedMoralityChoices.Find(Key)", "Id.Len()>82"):
            self.assertIn(token,query)
        hit=hero.split("float AMoonfallHeroPawn::CommitResidentCombatDamage(",1)[1].split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[0]
        self.assertIn("!Resident->bAmbientVisitor&&!Resident->ResidentId.IsNone()",hit)
        self.assertIn("ResolvedMoralityChoices.Num()>=1024",hit)
        self.assertLess(hit.index("ResolvedMoralityChoices.Add(DeathKey"),hit.index("if(!SaveWorldProgress())"))
        self.assertLess(hit.index("ResolvedMoralityChoices.Remove(DeathKey)"),hit.index("Resident->bResidentDefeated=true"))
        self.assertIn("Save->ResolvedMoralityChoices=ResolvedMoralityChoices;",hero)
        self.assertIn("ResolvedMoralityChoices=Save->ResolvedMoralityChoices;",hero)
        self.assertIn("if(Hero->IsResidentDeathRecorded(this))return false;",npc)
        restore=npc.split("void AMoonfallWorldNPC::RestoreRecordedResidentDeath(",1)[1].split("void AMoonfallWorldNPC::BeginPlay()",1)[0]
        self.assertLess(restore.index("Hero->IsResidentDeathRecorded(this)"),restore.index("Destroy();"))
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertLess(pulse.index("Retired.Add(Ref)"),pulse.index("RestoreRecordedResidentDeath(Hero)"))
        self.assertLess(pulse.index("RestoreRecordedResidentDeath(Hero)"),pulse.index("TryRestoreCompanionParty(Hero)"))

    def test_confirmed_resident_crime_uses_bounded_direct_witness_evidence(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hit=hero.split("float AMoonfallHeroPawn::CommitResidentCombatDamage(",1)[1].split("void AMoonfallHeroPawn::ResolveResidentMeleeHit(",1)[0]
        self.assertLess(hit.index("if(!SaveWorldProgress())"),hit.index("Mode->PublishResidentKillWitnesses(this,Resident)"))
        self.assertLess(hit.index("Resident->ResidentCombatHealth=After;"),hit.index("Mode->PublishResidentKillWitnesses(this,Resident)"))
        self.assertLess(hit.index("Mode->PublishResidentKillWitnesses(this,Resident)"),hit.index("Resident->Destroy()"))
        witness=mode.split("void AMoonfallUnrealGameMode::PublishResidentKillWitnesses(",1)[1].split("void AMoonfallUnrealGameMode::UnregisterLivingResident(",1)[0]
        for token in ("Victim->IsProtectedResident()", "Victim->GetResidentCombatHealth()!=0.f",
                      "NPC==Victim", "NPC->bAmbientVisitor", "Hero->IsResidentDeathRecorded(NPC)",
                      "Distance>FMath::Square(700.0)", "if(Insert>=4)continue;",
                      "if(Candidates.Num()==4)Candidates.RemoveAt(3)",
                      "PublishObservation(NPC->ResidentId,RumorId,Crime,true,300.f)",
                      "NPC->WitnessNearbyDanger(Now)", "NextResidentCrimeSerial%1024"):
            self.assertIn(token,witness)
        self.assertEqual(witness.count("LineTraceSingleByChannel("),2)
        self.assertLess(witness.index("LineTraceSingleByChannel("),witness.index("PublishObservation("))
        self.assertNotIn("TActorIterator",witness)
        self.assertNotIn("ReportWitnessToGuard(",witness)

    def test_guard_combat_cues_are_optional_and_follow_committed_events(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        helper=mode.split("void PlayGuardCombatPresentation(",1)[1].split("AMoonfallUnrealGameMode::AMoonfallUnrealGameMode()",1)[0]
        for token in ("Guard->IsActorBeingDestroyed()", "NM_DedicatedServer",
                      "Guard->GetResidentCombatHealth()<=0.f", "bRigAvailable",
                      "EMoonfallRigVisualTier::Minimal", "PresentationCues.Contains(Cue)",
                      "PlayPresentationCue(Cue)"):
            self.assertIn(token,helper)
        self.assertNotIn("ApplyMoonfallDamage",helper)
        strike=mode.split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        self.assertLess(strike.index("WarnedGuard=Guard;GuardWarningAt=Now;"),strike.index('TEXT("Guard.WarnHalt")'))
        self.assertIn("if(!Hero->bReduceMotion)PlayGuardCombatPresentation",strike)
        self.assertLess(strike.index("Hero->ApplyMoonfallDamageFrom(8.f,From);"),strike.index('TEXT("Guard.Strike")'))
        self.assertIn("StrikeGuard.Get()",strike)
        self.assertNotIn("Hero->",strike.split("Hero->ApplyMoonfallDamageFrom(8.f,From);",1)[1])

    def test_guard_warning_visibility_and_hud_eligibility(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        read=mode.split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[1].split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[0]
        for token in ("Hero->IsActorBeingDestroyed()", "!FMath::IsFinite(Hero->Health)",
                      "Hero->Health<=0.f", "Hero->bResidentContextOpen",
                      "Guard->GetResidentCombatHealth()<=0.f",
                      "Hero->IsResidentDeathRecorded(Guard)", "Hero->FocusedResident.Get()==Guard",
                      "FMath::Square(160.0)", "FMath::Abs(From.Z-To.Z)>75.0",
                      "From.ContainsNaN()", "To.ContainsNaN()"):
            self.assertIn(token,read)
        self.assertNotIn("LineTrace",read)
        self.assertNotIn("ResetWarning",read)
        strike=mode.split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        self.assertEqual(strike.count("LineTraceSingleByChannel("),1)
        self.assertLess(strike.index("LineTraceSingleByChannel("),strike.index("WarnedGuard=Guard;GuardWarningAt=Now;"))
        self.assertLess(strike.index("LineTraceSingleByChannel("),strike.index("Now-GuardWarningAt<4.0"))

    def test_guard_retaliation_requires_warning_contact_and_native_damage(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        strike=mode.split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        for token in ("GetWantedSeconds(Hero)<=0","!HasGuardPursuitEvidence(Guard)",
                      "Hero->IsResidentDeathRecorded(Guard)", "FMath::Square(160.0)",
                      "WarnedGuard.Get()!=Guard","Now-GuardWarningAt>8.0",
                      "Now-GuardWarningAt<4.0","Now-LastGuardStrikeAt<8.0",
                      "Hero->ApplyMoonfallDamageFrom(8.f,From)"):
            self.assertIn(token,strike)
        self.assertEqual(strike.count("LineTraceSingleByChannel("),1)
        self.assertLess(strike.index("LineTraceSingleByChannel("),strike.index("Hero->ApplyMoonfallDamageFrom("))
        self.assertLess(strike.index("LastGuardStrikeAt=Now;ResetWarning();"),strike.index("Hero->ApplyMoonfallDamageFrom("))
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertEqual(pulse.count("ResolveGuardConfrontation(Hero,ConfrontedGuard.Get())"),1)
        self.assertLess(pulse.index("SocialCandidates.Add(NPC);"),pulse.index("ResolveGuardConfrontation(Hero,ConfrontedGuard.Get())"))
        self.assertIn('TEXT("GUARD STRIKE | %ds")',hud)

    def test_modal_entry_immediately_cancels_only_own_guard_warning(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        cancel=mode.split("void AMoonfallUnrealGameMode::CancelGuardWarningForModalEntry(",1)[1].split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[0]
        for token in ("!HasAuthority()", "Hero->GetWorld()!=GetWorld()",
                      "WantedSuspect.Get()!=Hero", "!IsGuardCombatSuspended(Hero)",
                      "WarnedGuard.Reset();GuardWarningAt=-1.0;"):
            self.assertIn(token,cancel)
        for token in ("WantedUntil=", "LastGuardStrikeAt=", "GuardPursuitExpiry.Reset"):
            self.assertNotIn(token,cancel)
        for token in ("if(bAtlasOpen)NotifyGuardModalEntry(this);",
                      "if(bInventoryOpen)NotifyGuardModalEntry(this);",
                      "if(bOptionsOpen)NotifyGuardModalEntry(this);",
                      "bTalentWebOpen=true;"):
            self.assertIn(token,hero)
        self.assertEqual(hero.count("NotifyGuardModalEntry(this);"),6)
        self.assertRegex(hero,r"bTalentWebOpen=true;\s+NotifyGuardModalEntry\(this\);")
        import re
        self.assertEqual(len(re.findall(r"bResidentContextOpen = true;\s+NotifyGuardModalEntry\(this\);",hero)),2)

    def test_guard_combat_suspends_for_modal_panels(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=mode.split("bool IsGuardCombatSuspended(",1)[1].split("void PlayGuardCombatPresentation(",1)[0]
        for token in ("IsPaused()", "bInventoryOpen", "bOptionsOpen", "bAtlasOpen",
                      "bCharacterStatsOpen", "bSpellBookOpen", "bResidentContextOpen",
                      "bTalentWebOpen", "bCharacterRacePageOpen", "bCharacterRepPageOpen",
                      "bCharacterProfessionsPageOpen", "bQuestLogOpen"):
            self.assertIn(token,policy)
        pursuit=mode.split("bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(",1)[1].split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[0]
        warning=mode.split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[1].split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[0]
        strike=mode.split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        for section in (pursuit,warning,strike):
            self.assertIn("IsGuardCombatSuspended(Hero)",section)
        self.assertLess(pursuit.index("IsGuardCombatSuspended(Hero)"),pursuit.index("bPursuitBudgetUsed=true;"))
        self.assertLess(strike.index("IsGuardCombatSuspended(Hero)"),strike.index("ResetWarning();return false;"))
        self.assertNotIn("LineTrace",policy)

    def test_blocked_guard_pursuit_rotates_only_after_complete_registry_pass(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertIn("int32 BlockedPursuitIndex=INDEX_NONE;",pulse)
        self.assertIn("ResidentCountAtStart=PulseResidents.Num()",pulse)
        self.assertIn("ResidentWindowIndex(NextResidentPulseIndex,0,ResidentCountAtStart)",pulse)
        failed=pulse.index("if(bPursuitBudgetUsed)BlockedPursuitIndex=Index;")
        self.assertLess(pulse.index("if(TryAdvanceWantedGuard(NPC,Hero,bPursuitBudgetUsed))"),failed)
        self.assertLess(pulse.index("ConfrontedGuard=NPC;"),failed)
        rotate=pulse.index("NextResidentPulseIndex=MoonfallLivingSimulation::ResidentWindowIndex(BlockedPursuitIndex,1,ResidentCountAtStart);")
        for token in ("BlockedPursuitIndex!=INDEX_NONE", "ResidentCountAtStart>0",
                      "LivingResidents.Num()==ResidentCountAtStart",
                      "NextResidentPulseIndex==ResidentCursorAtStart"):
            self.assertLess(pulse.index(token,failed),rotate)
        self.assertLess(rotate,pulse.index("ResolveGuardConfrontation(Hero,ConfrontedGuard.Get())"))

    def test_guard_confrontation_turns_and_requires_frontal_contact(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pursuit=mode.split("bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(",1)[1].split("void AMoonfallUnrealGameMode::CancelGuardWarningForModalEntry(",1)[0]
        close=pursuit.split("if(Distance<=160.0)",1)[1].split("FVector Direction=Target-Start",1)[0]
        self.assertIn("ToSuspect.SizeSquared2D()<=1.0",close)
        self.assertIn("FMath::FixedTurn(FacingYaw,SuspectYaw,45.f)",close)
        self.assertLess(close.index("SetActorRotation"),close.index('TEXT("Confronting Suspect")'))
        warning=mode.split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[1].split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[0]
        strike=mode.split("bool AMoonfallUnrealGameMode::ResolveGuardConfrontation(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        gate="FMath::Abs(FMath::FindDeltaAngleDegrees(FacingYaw,SuspectYaw))>60.f"
        self.assertIn(gate,warning)
        self.assertLess(strike.index(gate),strike.index("WarnedGuard=Guard;GuardWarningAt=Now;"))
        self.assertLess(strike.index(gate),strike.index("Hero->ApplyMoonfallDamageFrom("))
        self.assertNotIn("LineTrace",warning)
        self.assertEqual(strike.count("LineTraceSingleByChannel("),1)

    def test_guard_pursuit_validates_swept_progress_and_facing(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pursuit=mode.split("bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(",1)[1].split("void AMoonfallUnrealGameMode::CancelGuardWarningForModalEntry(",1)[0]
        move=pursuit.index("Guard->AddActorWorldOffset(Move,true);")
        for token in ("Ground.ImpactPoint.ContainsNaN()", "OldGround.ImpactPoint.ContainsNaN()",
                      "Ground.ImpactNormal.ContainsNaN()"):
            self.assertLess(pursuit.index(token),move)
        progress=pursuit.index("ActualMove.SizeSquared2D()<=1.0")
        self.assertLess(move,pursuit.index("Guard->GetActorLocation()-Start"))
        self.assertLess(move,progress)
        self.assertLess(progress,pursuit.index('TEXT("Pursuing Suspect")'))
        self.assertLess(progress,pursuit.index("FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f)"))
        self.assertEqual(pursuit.count("LineTraceSingleByChannel("),3)
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertIn("if(bPursuitBudgetUsed)BlockedPursuitIndex=Index;",pulse)
        self.assertIn("if(!LiveResidentPulse()||!LiveResident(NPC))return;",pulse)
        self.assertIn("!NPC->IsActorBeingDestroyed()",pulse)

    def test_guard_pursuit_budget_only_charged_after_cheap_eligibility(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pursuit=mode.split("bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(",1)[1].split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[0]
        charge=pursuit.index("bPursuitBudgetUsed=true;")
        for token in ("bPursuitBudgetUsed||", "GetWantedSeconds(Hero)<=0",
                      "Guard->GetResidentCombatHealth()<=0.f",
                      "FMath::Square(500.0)", "FMath::Square(700.0)",
                      "MoonfallLivingSimulation::Severe"):
            self.assertLess(pursuit.index(token),charge)
        self.assertEqual(pursuit.count("bPursuitBudgetUsed=true;"),1)
        self.assertLess(charge,pursuit.index("LineTraceSingleByChannel("))
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertIn("TryAdvanceWantedGuard(NPC,Hero,bPursuitBudgetUsed)",pulse)
        self.assertNotIn("bPursuitBudgetUsed=true;",pulse)

    def test_guard_pursuit_requires_individual_evidence_and_bounded_safe_motion(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        pursuit=mode.split("bool AMoonfallUnrealGameMode::TryAdvanceWantedGuard(",1)[1].split("int32 AMoonfallUnrealGameMode::GetGuardStrikeWarningSeconds(",1)[0]
        for token in ("GetWantedSeconds(Hero)<=0","!HasGuardPursuitEvidence(Guard)",
                      "Hero->IsResidentDeathRecorded(Guard)", "FMath::Square(500.0)",
                      "FMath::Square(700.0)", "Distance<=160.0",
                      "FMath::Min(100.0,Distance-160.0)", "Ground.ImpactNormal.Z<0.7",
                      'TEXT("Pursuing Suspect")', 'TEXT("Confronting Suspect")'):
            self.assertIn(token,pursuit)
        self.assertEqual(pursuit.count("LineTraceSingleByChannel("),3)
        self.assertLess(pursuit.index("Ground.ImpactNormal.Z"),pursuit.index("Guard->AddActorWorldOffset(Move,true)"))
        self.assertNotIn("ApplyMoonfallDamage",pursuit)
        self.assertIn("GuardPursuitExpiry.Reset()",mode)
        self.assertIn("RecordGuardPursuitEvidence(Hero,Guard,Evidence.ExpiresAt)",mode)
        self.assertIn("RecordGuardPursuitEvidence(Hero,NPC,Evidence.ExpiresAt)",mode)
        self.assertIn("bPursuitBudgetUsed=true;",mode)
        self.assertIn("Mode->HasGuardPursuitEvidence(this)",npc)

    def test_wanted_status_requires_guard_evidence_and_expires_without_morality(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        read=mode.split("int32 AMoonfallUnrealGameMode::GetWantedSeconds(",1)[1].split("void AMoonfallUnrealGameMode::RecordWantedEvidence(",1)[0]
        self.assertIn("WantedSuspect.Get()!=Hero",read)
        self.assertIn("WantedUntil<=Now",read)
        self.assertIn("WantedUntil-Now,0.0,300.0",read)
        write=mode.split("void AMoonfallUnrealGameMode::RecordWantedEvidence(",1)[1].split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[0]
        self.assertIn("UGameplayStatics::GetPlayerPawn(this,0)!=Hero",write)
        self.assertIn("FMath::Min(ExpiresAt,Now+300.0)",write)
        self.assertNotIn("Morality",write+read)
        report=mode.split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[1].split("void AMoonfallUnrealGameMode::PublishResidentKillWitnesses(",1)[0]
        self.assertIn("Pending.Suspect.Get()!=Hero",report)
        self.assertLess(report.index("Society->ReportWitnessToGuard("),report.index("RecordWantedEvidence(Hero,Evidence.ExpiresAt)"))
        self.assertIn('TEXT("WANTED | Guard alert %d:%02d")',hud)
        self.assertIn("CrimeMode->GetWantedSeconds(Hero)",hud)

    def test_guard_investigation_requires_crime_evidence_and_bounded_patrol(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        evidence=world.split("bool UMoonfallLivingWorldSubsystem::GetGuardCrimeEvidence(",1)[1].split("bool UMoonfallLivingWorldSubsystem::RegisterEncounter(",1)[0]
        for token in ("!R.bCrime","R.ExpiresAt-Time","ResidentCrime_",
                      "R.bDirectWitness&&!R.bWitnessReport&&R.Hops==0&&R.Confidence==100",
                      "!R.bDirectWitness&&R.bWitnessReport&&R.Hops==1&&R.Confidence==90",
                      "if(!bDirect&&!bReported)continue;", "FVector::DistSquared(Home,R.Location)",
                      "MoonfallGuardReports::Valid(Candidate,true)"):
            self.assertIn(token,evidence)
        guard_policy=(SRC/"MoonfallGuardReportPolicy.h").read_text()
        for token in ("WatchRadius=1800.0","C.DistanceSq<=WatchRadius*WatchRadius","C.Remaining>0.0",
                      "std::isfinite(C.Remaining)","C.Confidence==90||C.Confidence==100"):
            self.assertIn(token,guard_policy)
        move=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("bGuard&&bUsePersonalityRoutines&&!bInConversation&&!bHoldCompanion",move)
        self.assertIn('LivingIntent=TEXT("Investigating Crime")',move)
        self.assertIn("CrimeEvidence.Location-AuthoredHomeLocation",move)
        self.assertIn("Direction.GetClampedToMaxSize2D(65.f)",move)
        self.assertIn("bInvestigatingCrime&&!bHoldPost&&!bSheltering&&!bNearHero",move)
        self.assertEqual(move.count("LineTraceSingleByChannel("),3)
        self.assertIn('return TEXT("Investigating Crime")',npc)
        self.assertNotIn("ApplyMoonfallDamage",move)

    def test_crime_reports_require_direct_evidence_and_live_guard_contact(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        header=(SRC/"MoonfallUnrealGameMode.h").read_text()
        report=mode.split("void AMoonfallUnrealGameMode::ProcessResidentCrimeReport(",1)[1].split("void AMoonfallUnrealGameMode::PublishResidentKillWitnesses(",1)[0]
        for token in ("PendingCrimeReports.RemoveAt(0)", "!Evidence.bCrime",
                      "!Evidence.bDirectWitness", "Evidence.bWitnessReport",
                      "Evidence.Confidence!=100", 'Candidate->SocialRole!=FName(TEXT("Guard"))',
                      "Candidate->SettlementId!=Witness->SettlementId",
                      "Hero->IsResidentDeathRecorded(Candidate)", "FMath::Square(300.0)",
                      "Known.bDirectWitness||Known.bWitnessReport", "PendingCrimeReports.Add(Pending)"):
            self.assertIn(token,report)
        self.assertIn("Pending.LastBlockedGuard=Guard;",report)
        self.assertIn("if(AfterBlocked)Guard=AfterBlocked;",report)
        self.assertIn("else if(bPassedBlocked)Guard=FirstEligible?FirstEligible:RetryGuard;",report)
        self.assertIn("TWeakObjectPtr<AMoonfallWorldNPC> LastBlockedGuard;",header)
        self.assertEqual(report.count("LineTraceSingleByChannel("),1)
        self.assertLess(report.index("LineTraceSingleByChannel("),report.index("Society->ReportWitnessToGuard("))
        self.assertNotIn("TActorIterator",report)
        self.assertIn("TInlineAllocator<32>> PendingCrimeReports",header)
        publish=mode.split("void AMoonfallUnrealGameMode::PublishResidentKillWitnesses(",1)[1].split("void AMoonfallUnrealGameMode::UnregisterLivingResident(",1)[0]
        self.assertIn("PendingCrimeReports.Num()<32",publish)
        self.assertLess(publish.index("Society->PublishObservation("),publish.index("PendingCrimeReports.Add("))
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1]
        self.assertEqual(pulse.count("ProcessResidentCrimeReport(Hero);"),1)
        self.assertLess(pulse.index("ProcessResidentCrimeReport(Hero);"),pulse.index("TryRestoreCompanionParty(Hero)"))

    def test_crossroads_service_roles_preserve_merchant_routines(self):
        arena=(SRC/"MoonfallArena.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        residents=arena.split("const FResident Residents[] = {",1)[1].split("};",1)[0]
        self.assertIn('{TEXT("Anvilkeeper"), 3, TEXT("StoneHearth"), TEXT("Blacksmith"), FVector(-1100.f,-350.f,60.f)}',residents)
        self.assertIn('{TEXT("Pip Hearthfoot"), 4, TEXT("Wanderers"), TEXT("Innkeeper"), FVector(-850.f,-350.f,60.f)}',residents)
        self.assertEqual(residents.count("{TEXT("),12)
        helper=npc.split("bool IsMerchantServiceRole(FName Role)",1)[1].split("bool AMoonfallWorldNPC::IsProtectedResident",1)[0]
        for role in ("Merchant","Blacksmith","Innkeeper"):
            self.assertIn(f'Role==FName(TEXT("{role}"))',helper)
        self.assertNotIn('Role==FName(TEXT("Guard"))',helper)
        self.assertIn("IsMerchantServiceRole(SocialRole)?RegionRole::Merchant",npc)
        self.assertIn("const bool bMerchant=IsMerchantServiceRole(SocialRole);",npc)
        self.assertIn("else if (IsMerchantServiceRole(SocialRole)) Role=ERole::Merchant;",npc)
        # Verify each service-role consumer, including the regional market dialogue.
        routine=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("FString AMoonfallWorldNPC::GetCurrentActivity()",1)[0]
        activity=npc.split("FString AMoonfallWorldNPC::GetCurrentActivity()",1)[1].split("bool AMoonfallWorldNPC::TryTalk(",1)[0]
        talk=npc.split("bool AMoonfallWorldNPC::TryTalk(",1)[1]
        self.assertEqual(routine.count("IsMerchantServiceRole(SocialRole)"),2)
        self.assertEqual(activity.count("IsMerchantServiceRole(SocialRole)"),1)
        self.assertIn('IsMerchantServiceRole(SocialRole))\n  Reaction = FText::FromString(TEXT("Browse my wares',talk)
        self.assertIn('IsMerchantServiceRole(SocialRole)\n     && (GetCurrentActivity() == TEXT("Resting")',talk)
        market=talk.split("// Market news is a read-only local observation",1)[1].split("// Alignment acknowledgement",1)[0]
        self.assertIn("const bool bService=IsMerchantServiceRole(SocialRole);",market)
        self.assertEqual(npc.count("IsMerchantServiceRole(SocialRole)"),9)
        self.assertIn('Welcome=IsMerchantServiceRole(SocialRole)?TEXT(" Your good name',npc)
        self.assertIn('IsMerchantServiceRole(SocialRole)?TEXT(" Trade continues',npc)
        self.assertIn("IsMerchantServiceRole(SocialRole)?ResidentAftermathRole::Service",npc)

    def test_guard_immediate_alerts_override_remembered_crime_and_idle_banter(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        routine=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        activity=npc.split("FString AMoonfallWorldNPC::GetCurrentActivity() const",1)[1].split("bool AMoonfallWorldNPC::SharesRace",1)[0]
        self.assertLess(routine.index('else if (bHoldPost) LivingIntent=TEXT("On Alert")'),routine.index('else if (bInvestigatingCrime) LivingIntent=TEXT("Investigating Crime")'))
        self.assertLess(routine.index('else if (bSheltering) LivingIntent=TEXT("Seeking Shelter")'),routine.index('else if (bInvestigatingCrime) LivingIntent=TEXT("Investigating Crime")'))
        self.assertLess(activity.index('return TEXT("On Alert")'),activity.index('return TEXT("Investigating Crime")'))
        self.assertLess(activity.index('return TEXT("Seeking Shelter")'),activity.index('return TEXT("Investigating Crime")'))
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        banter=helper.split("if(!bHasNews&&((bPriorityTurn",1)[1].split("const int32 Tier=",1)[0]
        for duty in ("Weather Patrol","Investigating Crime","Reviewing Reports","Regional Watch","Overseer Watch"):
            for actor in ("Speaker","Other"):
                self.assertIn(actor+'->LivingIntent==TEXT("'+duty+'")',banter)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertEqual(helper.count("ShareUsefulRumor("),1)

    def test_warning_recipients_prioritize_eligible_guards(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        source=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        self.assertIn("Distance>=FMath::Square(300.0)",helper)
        self.assertIn("FindUsefulRumor(Speaker->ResidentId,Other->ResidentId,&Priority)",helper)
        self.assertIn('WarningRecipientTier(Priority,Other->SocialRole==FName(TEXT("Guard")))',helper)
        self.assertIn("Tier<BestTier||(Tier==BestTier&&(Priority<BestPriority",helper)
        self.assertIn("Priority==BestPriority&&Distance>=BestDistance",helper)
        self.assertIn('Speaker->LivingIntent==TEXT("Weather Patrol")',helper)
        self.assertIn('Other->LivingIntent==TEXT("Weather Patrol")',helper)
        self.assertIn("if(OutPriority)*OutPriority=0;",source)
        self.assertIn("if(OutPriority)*OutPriority=BestPriority;",source)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertEqual(helper.count("ShareUsefulRumor("),1)

    def test_priority_messenger_rotation_is_bounded(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        source=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        warning=source.split("bool UMoonfallLivingWorldSubsystem::HasPriorityWarning(",1)[1].split("FName UMoonfallLivingWorldSubsystem::FindUsefulRumor",1)[0]
        self.assertIn("MoonfallSocialContact::PriorityPulse(SocialPulsePhase)",helper)
        self.assertIn("MoonfallSocialContact::NextPulse(SocialPulsePhase)",helper)
        self.assertIn("if(BestWarningPriority==0)",helper)
        self.assertIn("MoonfallSocialContact::NextSpeaker(Index,Candidates.Num())",helper)
        self.assertIn("if(!Eligible(Ordinary)||Ordinary->GetActorLocation().ContainsNaN())continue;",helper)
        self.assertIn("Offset<FMath::Min(4,Candidates.Num())",helper)
        self.assertIn("HasPriorityWarning(Candidate->ResidentId,&WarningPriority)",helper)
        self.assertIn("WarningPriority>BestWarningPriority",helper)
        self.assertIn("Speaker=Candidate;BestWarningPriority=WarningPriority;",helper)
        self.assertNotIn("Speaker=Candidate;break;",helper)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertEqual(helper.count("ShareUsefulRumor("),1)
        self.assertIn("R.bCrime||R.bWitnessReport||R.Location.ContainsNaN()",warning)
        self.assertIn("R.ExpiresAt-Time);",warning)
        self.assertIn("if(Priority<=100)continue;",warning)
        self.assertIn("!MoonfallRumorMemory::Live(Time,R.ExpiresAt)",warning)
        self.assertIn("Best=FMath::Max(Best,Priority);",warning)
        self.assertIn("if(OutPriority)*OutPriority=Best;",warning)
        self.assertIn("return Best>100;",warning)

    def test_voice_dialogue_opt_in_and_read_only(self):
        pawn=(SRC/"MoonfallHeroPawn.cpp").read_text()
        header=(SRC/"MoonfallHeroPawn.h").read_text()
        voice=(SRC/"MoonfallLocalVoice.cpp").read_text()
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        start=pawn.split("void AMoonfallHeroPawn::ToggleResidentVoice()",1)[1].split("void AMoonfallHeroPawn::StopResidentVoice()",1)[0]
        tick=pawn.split("void AMoonfallHeroPawn::TickResidentVoice()",1)[1].split("void AMoonfallHeroPawn::CloseResidentContext()",1)[0]
        gate=pawn.split("bool AMoonfallHeroPawn::CanUseResidentVoice()",1)[1].split("void AMoonfallHeroPawn::ToggleResidentVoice()",1)[0]
        for token in ("IsLocallyControlled()", "!GetWorld()->IsPaused()", "IsThisApplicationForeground()", "bResidentContextOpen", "!bResidentMerchantMenu"):
            self.assertIn(token,gate)
        self.assertLess(start.index("CanUseResidentVoice()"),start.index("Session->Start("))
        self.assertIn("GetEmotionalState(this)",start)
        self.assertIn("ResidentVoiceConversation.Resolve(Requested)",tick)
        self.assertIn("ResidentVoiceConversation.Record(Kind)",tick)
        self.assertIn("ResidentVoiceConversation={};",pawn.split("void AMoonfallHeroPawn::StopResidentVoice()",1)[1].split("FString AMoonfallHeroPawn::GetResidentVoiceStatus()",1)[0])
        self.assertIn("Voice->SetVoice(Token)",voice)
        self.assertIn("Voice->SetRate(FMath::Clamp(Rate,-3,3))",voice)
        self.assertIn("FTSTicker::GetCoreTicker()",start)
        self.assertIn("VoiceResident.Get()!=FocusedResident.Get()",tick)
        self.assertLess(tick.index("CanUseResidentVoice()"),tick.index("ResidentVoice->Poll("))
        self.assertIn("ResidentVoice->Speak(ResidentVoiceCaption)",tick)
        for token in ("ChooseResidentContextAction(", "TryTalk(", "SaveWorldProgress(", "BuyMerchantItem(", "AdjustNpcRelationship("):
            self.assertNotIn(token,tick)
        self.assertIn("StopResidentVoice();",pawn.split("void AMoonfallHeroPawn::CloseResidentContext()",1)[1].split("void AMoonfallHeroPawn::OpenFocusedResidentContext()",1)[0])
        self.assertIn("ClearResidentVoiceRecall();",pawn.split("void AMoonfallHeroPawn::EndPlay(",1)[1].split("void AMoonfallHeroPawn::ExportBugReport()",1)[0])
        clear=pawn.split("void AMoonfallHeroPawn::ClearResidentVoiceRecall()",1)[1].split("void AMoonfallHeroPawn::RememberResidentVoiceTopic(",1)[0]
        self.assertIn("StopResidentVoice();",clear)
        self.assertIn("ResidentVoiceRecall.Reset();",clear)
        self.assertIn("ResidentVoiceConversation.Last=FindResidentVoiceRecall(Resident).Last;",start)
        self.assertIn("case ETopic::Forget:{",tick)
        self.assertIn("case ETopic::SaveRecall:{",tick)
        self.assertIn("UpdateSavedResidentVoiceTopic(Resident,Memory.Last,Memory.Topics)",tick)
        save_recall=tick.split("case ETopic::SaveRecall:",1)[1].split("case ETopic::Forget:",1)[0]
        self.assertLess(save_recall.index("bResidentLastReplyGenerated||ResidentLastDivineQuestion.Kind!=EDivineQuestion::None"),save_recall.index("UpdateSavedResidentVoiceTopic(Resident,Memory.Last,Memory.Topics)"))

        self.assertIn("UpdateSavedResidentVoiceTopic(Resident,ETopic::Unknown)",tick)
        save_topic=pawn.split("bool AMoonfallHeroPawn::UpdateSavedResidentVoiceTopic(",1)[1].split("MoonfallVoiceDialogue::FRecall AMoonfallHeroPawn::FindResidentVoiceRecall",1)[0]
        self.assertIn("if(!CanPersistResidentVoice(Resident))return false;",save_topic)
        self.assertIn("if(SaveWorldProgress())return true;",save_topic)
        self.assertIn("else ResidentVoiceSavedTopics.Add(Id,Previous);",save_topic)
        self.assertIn("Save->ResidentVoiceSavedTopics=ResidentVoiceSavedTopics;",pawn)
        self.assertIn("MoonfallVoiceDialogue::ValidRecallCode(Pair.Value)",pawn)
        self.assertIn("Saved.Topics=MoonfallVoiceDialogue::RecallMask(Code)",pawn)
        self.assertIn("MoonfallVoiceDialogue::RecallMask(Previous)",save_topic)
        self.assertIn("ResidentVoiceSavedTopics.Add(Pair.Key,Pair.Value);",pawn)
        self.assertIn("UPROPERTY() TMap<FName,int32> ResidentVoiceSavedTopics;",(SRC/"MoonfallPersistentSave.h").read_text())
        self.assertIn("ForgetResidentVoiceTopic(Resident);",tick)
        self.assertLess(tick.index("ResidentVoice->Speak(ResidentVoiceCaption)"),tick.index("RememberResidentVoiceTopic(Resident,Kind)"))
        self.assertIn("Entry.Resident.Get()==Resident",pawn)
        self.assertIn("ResidentVoiceRecall.RemoveAt(0)",pawn)
        self.assertIn("ClearResidentVoiceRecall();",pawn.split("void AMoonfallHeroPawn::RespawnAtCheckpoint()",1)[1].split("++CombatLifecycleEpoch;",1)[0])
        self.assertIn("MoonfallVoiceDialogue::HitButton(MouseX-Left,MouseY-Top)",pawn)
        self.assertIn("GetResidentVoiceStatus()",hud)
        self.assertIn("L+ButtonLeft,T+ButtonTop,ButtonWidth,ButtonHeight",hud)
        self.assertIn("SPF_IS_NOT_XML",voice)
        self.assertIn("SPRST_INACTIVE_WITH_PURGE",voice)
        self.assertIn("Impl->Voice->WaitUntilDone(0)",voice)
        self.assertIn("MoonfallVoiceDialogue::PlaybackExpired(Now,Impl->SpeakingAt)",voice)
        self.assertIn("MoonfallVoiceDialogue::CanRearm(Now,Impl->PlaybackDoneAt,QueueEmpty)",voice)
        self.assertLess(voice.index("if(FAILED(Recognizer->SetRecoState(SPRST_INACTIVE_WITH_PURGE)))"),voice.index("Recognizer->SetInput(Token,TRUE)"))
        self.assertIn("IsPlayerControlled()",gate)
        self.assertIn("!bRespawnInProgress",gate)
        self.assertIn("!bSpellBookOpen&&!bQuestLogOpen",gate)
        self.assertLess(tick.index("ResidentVoice->Speak(ResidentVoiceCaption)"),tick.index("ResidentVoiceConversation.Record(Kind)"))
        self.assertLess(voice.index("!Impl->Mute()"),voice.index("SPF_ASYNC|SPF_PURGEBEFORESPEAK|SPF_IS_NOT_XML"))
        self.assertIn("TSharedPtr<FMoonfallLocalVoice> ResidentVoice;",header)
        ai=(SRC/"MoonfallLocalDialogueAI.cpp").read_text()
        plugin_root=SRC.parents[1]/"Plugins"/"MoonfallGemini"
        plugin=(plugin_root/"Source"/"MoonfallGemini"/"Private"/"MoonfallGeminiClient.cpp").read_text()
        self.assertIn("bool FMoonfallLocalDialogueAI::Enabled(){return true;}",ai)
        self.assertIn("Client.Start(System,Question,History,SceneJpeg)",ai)
        self.assertIn("MoonfallGeminiPolicy::RequestExpired(Now,Started,true,Client.IsVisionRequest())",ai)
        self.assertIn("bPendingVision=!SceneJpeg.IsEmpty()",plugin)
        self.assertIn("bVision?80000:50000",plugin)
        self.assertIn('TEXT("MIC PAUSED | LOCAL VISION")',pawn)
        self.assertIn("MaxResponse=65536",plugin)
        self.assertIn("InFlight.Increment()!=1",plugin)
        self.assertIn("MoonfallGeminiPolicy::CanStart(FPlatformTime::Seconds(),NextRequestAt)",plugin)
        self.assertIn("MoonfallGeminiPolicy::Cooldown(Status)",plugin)
        self.assertIn("Client.Timeout();Started=-1.0",ai)
        self.assertIn("ResidentGeminiStatus=ResidentVoiceAI->GetStatus();",tick)
        self.assertIn("ResidentGeminiStatus=LocalAI->GetStatus();",tick)
        self.assertIn('TEXT("MIC ON | LOCAL AI")',pawn)
        self.assertEqual(plugin.count("WinHttpConnect("),1)
        self.assertIn("MoonfallGeminiPolicy::LocalHttpStatus(Code)",plugin)
        self.assertIn("LocalTransportFailure(GetLastError())",plugin)
        self.assertIn("ERROR_WINHTTP_CANNOT_CONNECT",plugin)
        self.assertIn('TEXT("MIC ON | START OLLAMA")',pawn)
        self.assertIn('TEXT("MIC ON | CHECK AI SETUP")',pawn)
        self.assertIn('L"127.0.0.1",11434',plugin)
        self.assertIn('L"/api/chat"',plugin)
        self.assertIn('TEXT("gemma3:4b")',plugin)
        self.assertIn('const int32 MaxPairs=Budget.Pairs;',plugin)
        self.assertIn('FTCHARToUTF8(*Turn.Question).Length()',plugin)
        self.assertIn('if(Cost>Remaining)break;',plugin)
        self.assertIn('Selected.Num()-1',plugin)
        self.assertIn('TEXT("images")',plugin)
        self.assertIn('FBase64::Encode(SceneJpeg)',plugin)
        self.assertIn('BuildLocalPayload(System,Question,History,Payload,SceneJpeg,Profile)',plugin)
        self.assertIn("WINHTTP_ACCESS_TYPE_NO_PROXY",plugin)
        self.assertIn("WINHTTP_OPTION_REDIRECT_POLICY_NEVER",plugin)
        self.assertIn("WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION",plugin)
        self.assertIn("return CallLocal(SystemInstruction,Question,History,SceneJpeg,*Flag,Profile);",plugin)
        self.assertIn("Async(EAsyncExecution::ThreadPool",plugin)
        self.assertIn("if(Cancelled)*Cancelled=true;",plugin)
        for forbidden in ("CallGoogle(", "generativelanguage.googleapis.com", "x-goog-api-key", "CredReadW", "CredWriteW", "CredDeleteW", "AudioWav", "StartSpeech(", "ParseSpeech("):
            self.assertNotIn(forbidden,plugin)
        for forbidden in ("SPAO_RETAIN_AUDIO", "Reco->GetAudio(", "TakeRecognizedAudio", "waveInOpen", "waveOutWrite("):
            self.assertNotIn(forbidden,voice)
        for forbidden in ("OpenResidentGeminiSetup", "SavePersonalCredential", "HasCredential()", "Optional cloud setup"):
            self.assertNotIn(forbidden,pawn)
        self.assertNotIn("11434",ai)
        self.assertIn("HandleResidentPhrase(Phrase);",pawn)
        self.assertIn("ResidentVoice->StartTyped()",pawn)
        self.assertIn("CloseResidentTextOverlay();",pawn)
        self.assertIn("if(bTyped)return true;",voice)
        self.assertIn("if(bTyped)return !Reply.IsEmpty();",voice)
        self.assertIn("MoonfallVoiceDialogue::HitTextButton",pawn)
        self.assertIn("TextButtonWidth,ButtonHeight",hud)

        self.assertIn("IsSceneRequest(Words)",tick)
        self.assertIn("if(bSceneRequest)SceneJpeg=CaptureMoonfallGeminiScene(Resident);",tick)
        scene=(SRC/"MoonfallGeminiScene.cpp").read_text()
        self.assertIn("bCaptureEveryFrame=false",scene)
        self.assertIn("bCaptureOnMovement=false",scene)
        self.assertIn("Width=320,Height=180",scene)
        self.assertIn("Capture->DestroyComponent()",scene)
        self.assertNotIn("GameViewport",scene)

        self.assertNotIn("transcribe",voice)
        self.assertIn('TEXT("F12: NPC voice chat")',pawn)
        self.assertIn('"EnabledByDefault": true',(plugin_root/"MoonfallGemini.uplugin").read_text())
        self.assertIn("(bSceneRequest||UseAI(Requested,Kind,bResidentLastReplyGenerated))&&FMoonfallLocalDialogueAI::Enabled()",tick)
        self.assertIn("ResidentVoice->PauseForReply()",tick)
        self.assertLess(tick.index("ResidentVoice->PauseForReply()"),tick.index("SceneJpeg=CaptureMoonfallGeminiScene(Resident)"))
        self.assertLess(tick.index("ResidentVoice->PauseForReply()"),tick.index("LocalAI->Start(Facts,Phrase,ResidentAIHistory"))
        self.assertIn("GetNetMode()==NM_Standalone",gate)
        self.assertIn("GUsingNullRHI",scene)
        self.assertIn("NextSceneAt=Now+3.0",scene)
        self.assertIn("WINHTTP_OPTION_CONNECT_RETRIES",plugin)

        self.assertIn("ResidentVoiceAI->Poll(Generated)",tick)
        self.assertIn("ResidentVoice->Poll(Discarded)",tick)
        self.assertLess(tick.index("ResidentVoice->Poll(Discarded)"),tick.index("ResidentVoiceAI->Poll(Generated)"))
        self.assertIn("!bSpeaking&&!bWaitingForReply&&Phrase.IsEmpty()",voice)
        self.assertIn("Impl->bWaitingForReply=true;",voice)
        self.assertIn("Impl->bWaitingForReply=false;",voice)
        self.assertIn("if(Rememberable(Kind)){bResidentLastReplyGenerated=false;ResidentLastDivineQuestion={};}",tick)
        self.assertIn("ResidentVoiceConversation.Last=MoonfallVoiceDialogue::ETopic::Unknown;",tick)

        stop=pawn.split("void AMoonfallHeroPawn::StopResidentVoice()",1)[1].split("FString AMoonfallHeroPawn::GetResidentVoiceStatus()",1)[0]
        self.assertIn("ResidentVoiceAI->Cancel()",stop)
        self.assertIn("ResidentVoiceAI.Reset()",stop)
        self.assertIn("GetVoiceGod(Resident,this)>0",gate)
        self.assertIn("Council->GetVoiceLore(Resident,this)",tick)
        self.assertIn("ResidentStyle(std::string_view",tick)
        self.assertIn("Resident->GetLocalRegionalDanger()",tick)
        self.assertIn("ResolveResidentMemory(GetResidentDialogueOutcome(Resident->ResidentId),HasResidentContractMemory(Resident->ResidentId))",tick)
        self.assertIn("Contract(bDeedsKnown?GetResidentQuestState(Resident->ResidentId):-1)",tick)
        self.assertIn("Bond(bKnownResident?Resident->GetBondWithHero(this):101)",tick)
        self.assertIn("MoonfallLivingSimulation::WeatherName",tick)
        self.assertIn("bDeedsKnown=bKnownResident&&IsCompanionPartyRestoreReady()",tick)
        council=(SRC/"MoonfallDivineCouncil.cpp").read_text()
        lore=council.split("FString AMoonfallDivineCouncil::GetVoiceLore(",1)[1].split("FString AMoonfallDivineCouncil::AnswerVoiceLore(",1)[0]
        self.assertIn("GetVoiceGod(Participant,Hero)",lore)
        self.assertIn("DefeatReaction(Speaker,Other,History)",lore)
        self.assertIn("GetPersonalBond(Id,static_cast<int>(Other))",lore)
        answer=council.split("FString AMoonfallDivineCouncil::AnswerVoiceLore(",1)[1].split("FText AMoonfallDivineCouncil::TalkToGod(",1)[0]
        self.assertIn("GetVoiceGod(Participant,Hero)",answer)
        self.assertIn("Participant->CanHeroInteract(Hero)",answer)
        self.assertIn("DefeatReaction(Speaker,Other,History)",answer)
        self.assertIn("RecognitionLine(Speaker,Other)",answer)
        self.assertIn("GetRelationship(Id,Question.Relative)",answer)
        self.assertLess(tick.index("DivineCouncil->AnswerVoiceLore("),tick.index("UseAI(Requested,Kind,bResidentLastReplyGenerated)"))
        self.assertIn("Question=ResidentLastDivineQuestion;",tick)
        for forbidden in ("RecordDivineTestimony(", "SealedTestimony(", "SetDivineFamilyRecord(", "SaveWorldProgress("):
            self.assertNotIn(forbidden,answer)
        for forbidden in ("RecordDivineTestimony(", "SealedTestimony(", "SetDivineFamilyRecord(", "SaveWorldProgress("):
            self.assertNotIn(forbidden,lore)
        self.assertIn("ClearResidentAIContext();",stop)
        self.assertIn("LocalAI->Start(Facts,Phrase,ResidentAIHistory,SceneJpeg)",tick)
        self.assertIn("ResidentAIHistory.RemoveAt(0,Drop)",tick)
        self.assertIn("ResidentAIPendingQuestion.Empty()",tick)
        clear_ai=pawn.split("void AMoonfallHeroPawn::ClearResidentAIContext()",1)[1].split("void AMoonfallHeroPawn::StopResidentVoice()",1)[0]
        self.assertIn("ResidentAIHistory.Reset()",clear_ai)
        self.assertIn("RememberResidentLocalAI(VoiceResident.Get())",tick)
        self.assertIn("ForgetResidentLocalAI(Resident)",tick)
        self.assertIn("RestoreResidentLocalAI(Resident)",pawn)
        self.assertIn("RestoreResidentLocalAI(FocusedResident.Get())",pawn)
        self.assertIn("ResidentLocalAIMemory.Reset()",pawn)
        self.assertIn("constexpr int32 Capacity=32,Turns=6",pawn)
        self.assertIn("ResidentLastDivineQuestion={};",clear_ai)
        self.assertIn("ResidentAIPendingQuestion.Empty()",clear_ai)
        self.assertIn("case ETopic::Forget:{\n   ClearResidentAIContext();",tick)

    def test_unroutable_warning_defers_only_priority_selection(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.h").read_text()
        policy=(SRC/"MoonfallSocialContactPolicy.h").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        self.assertIn("LastUnroutableWarningAt=-1.0;",npc)
        self.assertIn("UnroutableWarningRetrySeconds=20.0",policy)
        self.assertIn("Now>=FailedAt&&Now-FailedAt<UnroutableWarningRetrySeconds",policy)
        self.assertLess(helper.index("if(bPriorityTurn)"),helper.index("DeferPriorityWarning("))
        self.assertLess(helper.index("DeferPriorityWarning("),helper.index("HasPriorityWarning("))
        self.assertIn("if(BestWarningPriority>100&&BestPriority<=100)Speaker->LastUnroutableWarningAt=ContactNow;",helper)
        self.assertIn("if(BestPriority>100&&Eligible(Speaker))Speaker->LastUnroutableWarningAt=-1.0;",helper)
        self.assertIn("if(BestWarningPriority>100)Speaker->LastUnroutableWarningAt=ContactNow;",helper)
        self.assertIn("if(BestWarningPriority>100&&Eligible(Speaker))Speaker->LastUnroutableWarningAt=ContactNow;",helper)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertEqual(helper.count("ShareUsefulRumor("),1)

    def test_warning_priority_preserves_relay_and_evidence_gates(self):
        source=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        selector=source.split("FName UMoonfallLivingWorldSubsystem::FindUsefulRumor(",1)[1].split("bool UMoonfallLivingWorldSubsystem::GetNearbyCombatReport",1)[0]
        self.assertLess(selector.index("R.bCrime"),selector.index("NewsPriority("))
        # Ranking may happen before lookup, but protected evidence must be
        # rejected before a candidate is accepted as the winning rumor.
        self.assertLess(selector.index("NewsPriority("),selector.index("Known->bDirectWitness"))
        self.assertLess(selector.index("Known->bDirectWitness"),selector.index("BestId=R.RumorId;"))
        self.assertLess(selector.index("!Known&&!CanAdmitNewAmbientNews("),selector.index("BestId=R.RumorId;"))
        self.assertIn("!R.bWitnessReport&&!R.Location.ContainsNaN()",selector)
        self.assertIn("Priority==BestPriority&&R.ExpiresAt>BestExpiry",selector)
        self.assertIn("NewsPriority(Confidence,bDanger,R.ExpiresAt-Time)",selector)

    def test_regional_guard_watch_uses_bounded_sectors_and_reports(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        move=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("(bReviewingCombatReport||bRegionalWatch||bRegimeWatch)",move)
        self.assertIn("GuardReport.Confidence,bReviewingCombatReport)",move)
        self.assertIn("RegionalWatchSector(GetTypeHash(ResidentId))",move)
        self.assertIn("AuthoredHomeLocation+FVector(Side,Front,0.f)",move)
        self.assertIn("!bSheltering && !bInConversation && !bHoldCompanion && !bNearHero",move)
        self.assertIn("static_assert(RegionalWatchSector(4u)==RegionalWatchSector(0u)",policy)

    def test_adaptive_defense_memory_is_observation_only(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        policy=(SRC/"MoonfallEliteTactics.h").read_text()
        self.assertIn("LearnedDefense.Observe(bParried?1:2,Now);",enemy)
        self.assertIn("(bPerfectDodge || bParried)",enemy)
        self.assertIn("LearnedDefense = {};",enemy)
        self.assertIn("Preferred!=LastBossAttackPattern",enemy)
        self.assertIn("LearnedDefense.Consume(Now);",enemy)
        self.assertIn("static_assert(TestDefenseMemory()",policy)
        self.assertIn("NextResponseAt=Now+12.f",policy)


    def test_companion_learns_bounded_defensive_priority(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        self.assertIn("Memory.Observe(Now);",mode)
        self.assertIn("Memory.PreferDefense(Now,Role)",mode)
        self.assertIn("ThreatAge>=0.f&&ThreatAge<=2.f&&CanAssist(LearnedThreat,ThreatAge)",mode)
        self.assertIn("CompanionLearnedThreatAt=-1.0;CompanionLearnedThreatCount=0;",mode)
        self.assertIn("(role==0||role==1)&&Count>=2",policy)
        self.assertIn("now-LastAt<1.0",policy)
        self.assertIn("now-LastAt<=8.0",policy)

    def test_persistent_personal_danger_memory_is_bounded_and_expires(self):
        schema=(SRC/"MoonfallNpcSocialSave.h").read_text()
        session=(SRC/"MoonfallNpcSocialSessionSubsystem.cpp").read_text()
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        self.assertIn("Save->Version!=1&&Save->Version!=2",session)
        self.assertIn("Save->Version=2;",session)
        self.assertIn("TArray<FMoonfallSavedNpcDanger> DangerEntries",schema)
        self.assertIn("Save->DangerEntries.Num()>MaxObservers",session)
        self.assertIn("CandidateDanger.Contains(Entry.Resident)",session)
        self.assertIn("DangerMemory=MoveTemp(PreviousDanger)",session)
        self.assertIn("Memory.Num()>=512",world)
        self.assertIn("Entry->ExpiresUtc<=Time",world)
        self.assertIn("Entry->ExpiresUtc>Time+300",world)
        self.assertIn("Society->RememberResidentDanger(ResidentId",npc)
        self.assertIn("Society->GetRememberedDanger(ResidentId,Region)",npc)

    def test_shared_danger_learning_is_local_credible_and_temporary(self):
        world=(SRC/"MoonfallLivingWorldSubsystem.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        body=world.split("int32 UMoonfallLivingWorldSubsystem::GetSharedDanger(",1)[1].split("bool UMoonfallLivingWorldSubsystem::ResetNpcSocialSession",1)[0]
        for guard in ("R.bCrime","R.bDirectWitness","R.bWitnessReport","R.Hops!=1","R.Confidence<70",
                      "R.ExpiresAt<=Time","RegionFromWorldX(R.Location.X)!=Region","FMath::Square(1200.0)"):
            self.assertIn(guard,body)
        self.assertIn("35+Remaining*35/180",body)
        self.assertNotIn("RememberResidentDanger(",body)
        self.assertIn("Society->GetSharedDanger(ResidentId,AuthoredHomeLocation,Region)",npc)

    def test_social_contact_cache_preserves_pulse_budget(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.h").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        self.assertIn("ObstructedContacts[4]",npc)
        self.assertIn("Resident->GetWorld()==World",helper)
        self.assertIn("!World->IsPaused()",helper)
        self.assertIn("for(const auto& Entry:Speaker->ObstructedContacts)",helper)
        self.assertIn("ObstructionSlot(Times,Same,ContactNow)",helper)
        self.assertIn("Entry.Listener==Listener->ResidentId)Entry={}",helper)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)

    def test_faction_news_respects_mutual_trust_and_existing_budget(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        policy=(SRC/"MoonfallLivingWorldPolicy.h").read_text()
        helper=mode.split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[1].split("int32 AMoonfallUnrealGameMode::GetRegionalDanger",1)[0]
        eligible=helper.split("const auto Eligible=",1)[1].split("};",1)[0]
        self.assertIn("!Resident->SettlementId.IsNone()",eligible)
        self.assertIn("if (!Eligible(Speaker)) return;",helper)
        self.assertIn("if (!Eligible(Other)",helper)
        self.assertLess(helper.index("LineTraceSingleByChannel("),helper.index("if(!Eligible(Speaker)||!Eligible(Listener))return;"))
        self.assertLess(helper.index("if(!Eligible(Speaker)||!Eligible(Listener))return;"),helper.index("Society->ShareUsefulRumor("))
        self.assertIn("!Speaker->FactionId.IsNone()",helper)
        self.assertIn("GetNpcRelationship(Other->ResidentId,Speaker->ResidentId,ListenerAttitude)",helper)
        self.assertIn("FMath::Square(300.0)",helper)
        self.assertEqual(helper.count("LineTraceSingleByChannel("),1)
        self.assertEqual(helper.count("ShareUsefulRumor("),1)
        self.assertIn("static_assert(!CanExchangeSettlementNews(false,false,100,100)",policy)
        self.assertIn("static_assert(!CanExchangeSettlementNews(false,true,-1,0)",policy)

    def test_regional_resident_routines_preserve_existing_priorities(self):
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        lookup=npc.split("int32 AMoonfallWorldNPC::GetLocalRegionalDanger()",1)[1].split("void AMoonfallWorldNPC::WitnessNearbyDanger",1)[0]
        for guard in ("bAmbientVisitor","!bUsePersonalityRoutines","AuthoredHomeLocation.Y>-1800.f",'TEXT("Firstlight")'):
            self.assertIn(guard,lookup)
        routine=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("int32 AMoonfallWorldNPC::GetBondWithHero",1)[0]
        self.assertIn("!bInConversation&&!bHoldCompanion&&!bSheltering&&!bHoldPost",routine)
        self.assertIn("if(bUsePersonalityRoutines||bSheltering||bHoldPost||bGuide||bRoutineHome||bRegionalHome||bRegionalWatch||bRegimeWatch||Regional==RegionRoutine::CautiousWork||bReviewingCombatReport||bInvestigatingCrime||(bGuard&&FVector::DistSquared2D(GetActorLocation(),AuthoredHomeLocation)>FMath::Square(65.0)))",routine)
        self.assertIn("RegionalRoutineStepLimit(Regional)",routine)
        self.assertIn("RegionalAllowsSocial(NPC->GetLocalRegionalDanger())",mode)
        self.assertLess(mode.index("if(bRecruited||ReturningCompanion.Get()==NPC)return;"),mode.index("NPC->AdvanceLivingRoutine(Now,HeroLocation,"))
 
    def test_companion_reconciliation_uses_bounded_navigation_and_valid_threats(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(SRC/"MoonfallWorldNPC.cpp").read_text()
        strike=mode.split("void AMoonfallUnrealGameMode::TryLocalCompanionStrike(",1)[1].split("\n}",1)[0]
        self.assertIn("CanCompanionSupportOffensively(Scout->CompanionHealth)",strike)
        self.assertIn("!CanAssist(Enemy,Age)",strike)
        self.assertEqual(strike.count("LineTraceSingleByChannel("),1)
        move=npc.split("bool AMoonfallWorldNPC::AdvanceFollowerToward(",1)[1].split("bool AMoonfallWorldNPC::TrySafeFollowerCatchup(",1)[0]
        self.assertEqual(move.count("LineTraceSingleByChannel("),3)
        self.assertEqual(move.count("FindPathToLocationSynchronously("),1)
        self.assertIn("FollowerStepBudget(Remaining,FollowerLastStep",move)
        self.assertIn("RoadTravelStepBudget(Remaining,MaxStep)",move)
        self.assertIn("bAmbientVisitor&&bSupplyCaravan",move)
        self.assertIn("Ground.ImpactPoint.ContainsNaN()",move)
        self.assertLess(move.index("AddActorWorldOffset(Move,true)"),move.index("if(!StillMoving())return false;"))
        self.assertLess(move.index("if(!StillMoving())return false;"),move.index("FollowerLastStep=FMath::Min"))
        self.assertIn("FollowerBlockedSteps>=7?2:FollowerBlockedSteps+1",move)
        self.assertIn("FMath::FixedTurn(CurrentYaw,DesiredYaw,45.f)",move)
        self.assertIn("CompanionTravelFormation(Velocity.SizeSquared2D()",mode)

    def test_pack_coordination_isolates_floors_and_practice_actors(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        block=enemy.split("// Small-pack coordination:",1)[1].split("// Alternate quick strikes",1)[0]
        for guard in ("Other->ActorHasTag(PracticeSimulationTag)","AllyPosition.ContainsNaN()",
                      "FMath::Abs(AllyPosition.Z-PackOrigin.Z)>100.0"):
            self.assertLess(block.index(guard),block.index("++ConsideredAllies;"))
        self.assertIn("ScannedActors < 64 && ConsideredAllies < 32",block)
        self.assertEqual(block.count("TActorIterator<AMoonfallEnemy>"),1)
        self.assertIn("ShouldYieldAttackSlot(NearbyWindingAllies)",block)
        self.assertIn("AddActorWorldOffset(Offset,true,&YieldHit)",block)

    def test_ranged_projectile_preserves_target_and_collision_boundaries(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        self.assertIn("LockedRangedAimPoint=HeroPosition+",enemy)
        self.assertIn("SpawnedProjectile->Initialize(this,Hero,ProjectileDamage",enemy)
        self.assertIn("if(Hero!=IntendedHero.Get())return;",projectile)
        impact=projectile.split("void AMoonfallEnemyProjectile::ResolveHeroImpact(",1)[1]
        self.assertIn("if(bResolved||!HasAuthority()||IsActorBeingDestroyed()||!GetWorld())return;",impact)
        self.assertLess(impact.index("if(bResolved||!HasAuthority()"),impact.index("bResolved=true;"))
        self.assertIn("InitialLifeSpan=3.5f;",projectile)
        self.assertIn("PrimaryActorTick.bCanEverTick=false;",projectile)
        self.assertIn("bSweepCollision=true;",projectile)
        self.assertLess(projectile.index("bResolved=true;",projectile.index("void AMoonfallEnemyProjectile::ResolveHeroImpact")),projectile.index("Hero->ApplyMoonfallDamageFromMeasured("))

    def test_ranged_shooter_revalidates_after_projectile_spawn_callbacks(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        block=enemy.split("AMoonfallEnemyProjectile* SpawnedProjectile=nullptr;",1)[1].split("if (bBoss) DrawDebugSphere",1)[0]
        guard=block.split("SpawnedProjectile->FinishSpawning(ProjectileTransform);",1)[1].split("bComboSecondHitPending=false;",1)[0]
        for token in ("!IsValid(this)","IsActorBeingDestroyed()","!GetWorld()",
                      "!FMath::IsFinite(Health)","Health<=0.f","!HasLiveEncounterParent()"):
            self.assertIn(token,guard)
        self.assertIn("return;",guard)
        self.assertLess(block.index("!HasLiveEncounterParent()"),block.index("OnRangedProjectileFired("))

    def test_projectile_launch_snapshots_aim_and_revalidates_before_finish(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        block=enemy.split("AMoonfallEnemyProjectile* SpawnedProjectile=nullptr;",1)[1].split("if (bBoss) DrawDebugSphere",1)[0]
        self.assertLess(block.index("const FVector CommittedAim=LockedRangedAimPoint;"),block.index("SpawnActorDeferred"))
        self.assertIn("Direction=(CommittedAim-ProjectileMuzzle).GetSafeNormal()",block)
        self.assertIn("OnRangedProjectileFired(ProjectileMuzzle,CommittedAim,bCommittedCaster)",block)
        guard=block.split("const auto CanFinishLaunch=",1)[1].split("// The bolt travels",1)[0]
        for token in ("LaunchWorld.IsValid()","Hero->GetWorld()==LaunchWorld.Get()","Hero->IsPlayerControlled()",
                      "HasLiveEncounterParent()","Hero->Health>0.f"):
            self.assertIn(token,guard)
        self.assertGreaterEqual(block.count("CanFinishLaunch()"),3)
        self.assertIn("else SpawnedProjectile->Destroy();",block)
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        init=projectile.split("void AMoonfallEnemyProjectile::Initialize(",1)[1].split("void AMoonfallEnemyProjectile::HandleBeginOverlap",1)[0]
        for event,mutation in (("SetOwner(InSourceEnemy);","Collision->IgnoreActorWhenMoving"),
                               ("SetActorRotation(SafeDirection.Rotation());","ProjectileMovement->InitialSpeed")):
            after=init.split(event,1)[1].split(mutation,1)[0]
            self.assertIn("!IsValid(this)||IsActorBeingDestroyed()||bResolved",after)
            self.assertIn("!SourceEnemy.IsValid()||!IntendedHero.IsValid()",after)

    def test_projectile_callbacks_validate_collision_and_retire_blocked_shots(self):
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        overlap=projectile.split("void AMoonfallEnemyProjectile::HandleBeginOverlap(",1)[1].split("void AMoonfallEnemyProjectile::HandleComponentHit(",1)[0]
        hit=projectile.split("void AMoonfallEnemyProjectile::HandleComponentHit(",1)[1].split("void AMoonfallEnemyProjectile::ResolveHeroImpact(",1)[0]
        for body,component in ((overlap,"OverlappedComponent!=Collision"),(hit,"HitComponent!=Collision")):
            for guard in ("bResolved","!HasAuthority()","IsActorBeingDestroyed()","!IsValid(Collision)",component):
                self.assertLess(body.index(guard),body.index("ResolveHeroImpact(OtherActor)"))
        self.assertLess(hit.index("!Hit.bBlockingHit"),hit.index("ResolveHeroImpact(OtherActor)"))
        self.assertLess(hit.index("OtherActor==IntendedHero.Get()"),hit.index("ResolveHeroImpact(OtherActor)"))
        self.assertLess(hit.index("ResolveHeroImpact(OtherActor)"),hit.index("bResolved=true;"))
        self.assertLess(hit.index("bResolved=true;"),hit.index("Destroy();"))

    def test_projectile_cover_and_stop_share_one_resolution(self):
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        self.assertIn("OnProjectileStop.AddDynamic(this,&AMoonfallEnemyProjectile::HandleProjectileStop)",projectile)
        hit=projectile.split("void AMoonfallEnemyProjectile::HandleComponentHit(",1)[1].split(
            "void AMoonfallEnemyProjectile::HandleProjectileStop(",1)[0]
        stop=projectile.split("void AMoonfallEnemyProjectile::HandleProjectileStop(",1)[1].split(
            "bool AMoonfallEnemyProjectile::CanPublishFlightFeedback()",1)[0]
        event=hit.index("OnProjectileBlocked(")
        for token in ("bResolved=true;", "OtherActor!=IntendedHero.Get()", "OtherActor!=SourceEnemy.Get()",
                      "!Hit.ImpactPoint.ContainsNaN()", "!Hit.ImpactNormal.ContainsNaN()",
                      "!Hit.ImpactNormal.IsNearlyZero()", "CanPublishFlightFeedback()"):
            self.assertLess(hit.index(token),event)
        self.assertIn("if(bResolved||!HasAuthority()||IsActorBeingDestroyed())return;",stop)
        self.assertIn("HandleComponentHit(Collision,Hit.GetActor(),Hit.GetComponent()",stop)
        self.assertNotIn("ApplyMoonfallDamageFrom(",stop)
        self.assertNotIn("OnProjectileBlocked(",stop)
        self.assertEqual(projectile.count("OnProjectileBlocked("),1)
        self.assertIn("PrimaryActorTick.bCanEverTick=false;",projectile)

    def test_projectile_expiry_is_cosmetic_and_callback_safe(self):
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        feedback=projectile.split("bool AMoonfallEnemyProjectile::CanPublishFlightFeedback()",1)[1].split(
            "void AMoonfallEnemyProjectile::ResolveHeroImpact(",1)[0]
        for token in ("GetWorld()->IsPaused()", "NM_DedicatedServer", "Source->HasLiveEncounterParent()",
                      "Source->GetWorld()==GetWorld()", "Hero->GetController()==IntendedController.Get()",
                      "UGameplayStatics::GetPlayerPawn(this,0)==Hero", "Hero->Health>0.f"):
            self.assertIn(token,feedback)
        expiry=projectile.split("void AMoonfallEnemyProjectile::LifeSpanExpired()",1)[1]
        self.assertLess(expiry.index("bResolved=true;"),expiry.index("OnProjectileExpired("))
        self.assertIn("!EndPoint.ContainsNaN()&&CanPublishFlightFeedback()",expiry)
        self.assertIn("if(IsValid(this)&&!IsActorBeingDestroyed())Super::LifeSpanExpired();",expiry)
        self.assertNotIn("ApplyMoonfallDamageFrom(",expiry)
        self.assertNotIn("OnProjectileImpact(",expiry)
        self.assertEqual(projectile.count("OnProjectileExpired("),1)

    def test_projectile_impact_revalidates_source_after_callbacks(self):
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        impact=projectile.split("void AMoonfallEnemyProjectile::ResolveHeroImpact(",1)[1]
        self.assertLess(impact.index("if(Hero!=IntendedHero.Get())return;"),impact.index("Destroy();"))
        self.assertLess(impact.index("!FMath::IsFinite(Damage)"),impact.index("Hero->ApplyMoonfallDamageFromMeasured("))
        live=impact.split("const auto LiveSource=",1)[1].split("const auto LiveTarget=",1)[0]
        for guard in ("!IsValid(this)","!ImpactWorld.IsValid()","GetWorld()!=ImpactWorld.Get()",
                      "SourceEnemy.Get()","Source->GetWorld()==ImpactWorld.Get()",
                      "Source->Health>0.f","Source->HasLiveEncounterParent()"):
            self.assertIn(guard,live)
        self.assertEqual(impact.count("if(auto* Source=LiveSource())"),4)
        self.assertIn("if(!IsValid(this)||IsActorBeingDestroyed()||GetWorld()!=ImpactWorld.Get())return;",impact)

    def test_projectile_rechecks_both_combatants_after_dodge_reward(self):
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        impact=projectile.split("void AMoonfallEnemyProjectile::ResolveHeroImpact(",1)[1]
        target=impact.split("const auto LiveTarget=",1)[1].split("const bool bDodged=",1)[0]
        for guard in ("ImpactWorld.IsValid()", "IntendedHero.Get()==Hero", "IsValid(Hero)",
                      "!Hero->IsActorBeingDestroyed()", "Hero->GetWorld()==ImpactWorld.Get()",
                      "Hero->IsPlayerControlled()", "FMath::IsFinite(Hero->Health)", "Hero->Health>0.f"):
            self.assertIn(guard,target)
        reward=impact.index("const bool bDodged=Hero->TryRewardPerfectDodge();")
        validate=impact.index("if(!LiveTarget()||!LiveSource()){Destroy();return;}")
        self.assertLess(reward,validate)
        self.assertLess(validate,impact.index("if(bDodged)"))
        self.assertLess(validate,impact.index("Hero->ApplyMoonfallDamageFromMeasured("))
        self.assertLess(validate,impact.index("Source->NotifyRangedProjectileCountered(true)"))

    def test_measured_projectile_damage_reports_only_the_current_hit(self):
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        wrapper=hero.split("bool AMoonfallHeroPawn::ApplyMoonfallDamageFromMeasured(",1)[1].split(
            "float AMoonfallHeroPawn::GetEquipmentArmorMitigation",1)[0]
        self.assertLess(wrapper.index("ActualDamage=0.f;"),wrapper.index("ResultGuard(PendingIncomingDamageResult,&ActualDamage)"))
        self.assertIn("return ApplyMoonfallDamageFrom(Amount, SourceLocation);",wrapper)
        damage=hero.split("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount)",1)[1].split(
            "void AMoonfallHeroPawn::CycleGraphicsQuality",1)[0]
        self.assertLess(damage.index("PendingIncomingDamageResult=nullptr;"),damage.index("OnGuardImpact("))
        self.assertLess(damage.index("const float DamageTaken = PreviousHealth - Health;"),
                        damage.index("if(ActualDamageResult)*ActualDamageResult=FMath::IsFinite(DamageTaken)"))
        self.assertLess(damage.index("if(ActualDamageResult)*ActualDamageResult=FMath::IsFinite(DamageTaken)"),
                        damage.index("CancelExecutionPresentation();"))
        impact=projectile.split("void AMoonfallEnemyProjectile::ResolveHeroImpact(",1)[1].split(
            "void AMoonfallEnemyProjectile::LifeSpanExpired",1)[0]
        self.assertIn("Hero->ApplyMoonfallDamageFromMeasured(Damage,DamageSource,ActualDamage,false,0,&GuardFeedback)",impact)
        self.assertIn("MoonfallAttackOutcome::FiniteHealthLoss(ActualDamage)",impact)
        self.assertIn("else if(MoonfallAttackOutcome::MayPlayHitSound(Outcome))Source->OnEnemyAttack();",impact)
        self.assertIn("OnProjectileContactResolved(FName(TEXT(\"Dodge\")),0.f,ImpactPoint)",impact)
        self.assertIn("Outcome==MoonfallAttackOutcome::EResult::Hit?ActualDamage:0.f",impact)
        self.assertEqual(impact.count("OnProjectileContactResolved("),2)
        self.assertLess(impact.index("bResolved=true;"),impact.index("OnProjectileContactResolved("))

    def test_projectile_direction_and_target_ownership(self):
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        init=projectile.split("void AMoonfallEnemyProjectile::Initialize(",1)[1].split(
            "void AMoonfallEnemyProjectile::HandleBeginOverlap(",1)[0]
        impact=projectile.split("void AMoonfallEnemyProjectile::ResolveHeroImpact(",1)[1]
        self.assertIn("IntendedController=TargetHero->GetController()",init)
        self.assertIn("IntendedCombatEpoch=TargetHero->GetCombatLifecycleEpoch();",init)
        self.assertIn("Hero->IsCombatLifecycleCurrent(IntendedCombatEpoch)",impact)
        self.assertLess(impact.index("Hero->IsCombatLifecycleCurrent(IntendedCombatEpoch)"),impact.index("Hero->TryRewardPerfectDodge()"))
        self.assertIn("FlightDirection=SafeDirection",init)
        self.assertEqual(projectile.count("OtherComponent==Hero->GetCapsuleComponent()"),2)
        self.assertIn("Hero->GetController()!=IntendedController.Get()",impact)
        self.assertIn("Hero->GetController()==IntendedController.Get()",impact)
        self.assertIn("UGameplayStatics::GetPlayerPawn(this,0)==Hero",impact)
        self.assertIn("!ImpactWorld->IsPaused()",impact)
        self.assertIn("Hero->GetActorLocation()-FlightDirection*100.f",impact)
        self.assertIn("Hero->ApplyMoonfallDamageFromMeasured(Damage,DamageSource,ActualDamage,false,0,&GuardFeedback)",impact)
        self.assertIn("OnProjectileImpact(ImpactPoint,bParried,false)",impact)

    def test_support_triage_selects_reachable_candidates(self):
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        scan=enemy.split("AMoonfallEnemy* SupportCandidate=nullptr;",1)[1].split(
            "// Prefer healing critical allies",1)[0]
        self.assertIn("ScannedActors < 64 && ConsideredAllies < 32",scan)
        self.assertIn("SupportAttemptsUsed>=0",scan)
        self.assertIn("MoonfallPackTactics::BetterSupport(Priority,HealPriority)",scan)
        self.assertIn("MoonfallPackTactics::BetterSupport(Priority,WardPriority)",scan)
        self.assertLess(scan.index("if(bBetterHeal||bBetterWard)"),scan.index("LineTraceSingleByChannel(TriageBlock"))
        self.assertLess(scan.index("LineTraceSingleByChannel(TriageBlock"),scan.index("SupportCandidate=Other"))
        self.assertLess(scan.index("LineTraceSingleByChannel(TriageBlock"),scan.index("WardCandidate=Other"))

    def test_boss_minion_pair_is_bounded_and_parent_owned(self):
        dungeon=(SRC/"MoonfallDungeonLayout.cpp").read_text()
        enemy=(SRC/"MoonfallEnemy.cpp").read_text()
        projectile=(SRC/"MoonfallEnemyProjectile.cpp").read_text()
        boss=dungeon.split("bool AMoonfallDungeonLayout::StartFinalBossChamber(",1)[1]
        self.assertIn("HasAuthority()&&Rank>=3",boss)
        self.assertIn("MinionIndex<2",boss)
        self.assertIn("MinionAttempt<3",boss)
        self.assertIn("Minion->EncounterBoss=Boss",boss)
        self.assertIn("BossMinions.Num()!=2) RollbackBossMinions()",boss)
        self.assertIn("if(HasAuthority()&&!HasLiveEncounterParent()){Destroy();return;}",enemy)
        self.assertIn("Parent->DungeonChamberIndex==DungeonChamberIndex",enemy)
        self.assertIn("bParentWinding || MoonfallPackTactics::ShouldYieldAttackSlot",enemy)
        self.assertIn("!Enemy->HasLiveEncounterParent()",projectile)

    def test_atlas_mastery_completion_requires_all_orbs_and_trails(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        start=hud.index("const bool bRegionMasteryComplete=")
        block=hud[start:hud.index("DrawText(MasteryProgress",start)]
        self.assertIn("Orbs==MoonfallSkillMastery::RouteOrbsPerRegion",block)
        self.assertIn("&& Trails==MoonfallSkillMastery::TrailsPerRegion",block)
        self.assertIn('TEXT("COMPLETE %d/%d | %d/%d")',block)
        self.assertIn('TEXT("ORBS %d/%d | TRAILS %d/%d")',block)

    def test_ambient_greetings_rotate_without_new_encounter_state(self):
        mode=(SRC/"MoonfallUnrealGameMode.cpp").read_text()
        pulse=mode.split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[1].split("void AMoonfallUnrealGameMode::SetDungeonSlotReady",1)[0]
        self.assertIn("EncounterDialogueVariant(Region,Phase)",pulse)
        for name in ("MerchantGreetings","PatrolGreetings","WayfarerGreetings","DisputeGreetings"):
            greetings=pulse.split(name+"[3]={",1)[1].split("};",1)[0]
            self.assertEqual(greetings.count('TEXT("'),3)
            if name=="MerchantGreetings":
                merchant=pulse.split("Visitor->SocialRole=FName(TEXT(\"Merchant\"));",1)[1].split("break;",1)[0]
                self.assertIn("Visitor->Greeting=FText::FromString(bReliefCaravan?",merchant)
                self.assertIn(":MerchantGreetings[DialogueVariant]);",merchant)
            else:
                self.assertIn("FText::FromString("+name+"[DialogueVariant])",pulse)
        self.assertIn("RegionRumors[Region]",pulse)
        self.assertNotIn("SetTimer(",pulse)

class AtlasResolutionContract(unittest.TestCase):
    def test_atlas_scaling_and_input_use_same_logical_space(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        atlas=hud.split("if (Hero->bAtlasOpen) {",1)[1].split("if (Hero->bOptionsOpen) {",1)[0]
        self.assertIn("MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY)",atlas)
        self.assertIn("AtlasPointerX=AtlasViewport.ToLogical(AtlasPointerX)",atlas)
        self.assertIn("AtlasPointerY=AtlasViewport.ToLogical(AtlasPointerY)",atlas)
        self.assertIn("Size*AtlasScale",atlas)
        self.assertIn("J::PageRows(AtlasViewport.Height)",atlas)
        clicks=hero.split("// Keep hit tests in sync with MoonfallCombatHUD's Atlas panel.",1)[1].split("// All native modal panels own their mouse input",1)[0]
        self.assertIn("MouseX=AtlasViewport.ToLogical(MouseX);MouseY=AtlasViewport.ToLogical(MouseY);",clicks)
        self.assertIn("MoonfallQuestJournal::PageRows(AtlasViewport.Height)",clicks)
        self.assertIn("J::PageRows(AtlasViewport.Height)",hero)

class ResidentResolutionContract(unittest.TestCase):
    def test_resident_scaled_hover_and_click_share_geometry(self):
        hud=(SRC/"MoonfallCombatHUD.cpp").read_text()
        hero=(SRC/"MoonfallHeroPawn.cpp").read_text()
        panel=hud.split("// Native Canvas resident menu.",1)[1].split("if (Hero->bAtlasOpen)",1)[0]
        self.assertIn("MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY)",panel)
        self.assertIn("GetResidentContextPanelHeight(ResidentViewport.Height)",panel)
        self.assertIn("CursorX=ResidentViewport.ToLogical(CursorX);CursorY=ResidentViewport.ToLogical(CursorY);",panel)
        self.assertIn("Size*ResidentScale",panel)
        self.assertIn("false,ResidentScale);",panel)
        surface=hero.split("bool AMoonfallHeroPawn::HasResidentContextPointerSurface(",1)[1].split("\n}",1)[0]
        self.assertIn("ViewportWidth=ResidentViewport.Width;ViewportHeight=ResidentViewport.Height;",surface)
        click=hero.split("if (!HasResidentContextPointerSurface(Width,Height)",1)[1].split("\n}",1)[0]
        self.assertIn("MouseX=ResidentViewport.ToLogical(MouseX);MouseY=ResidentViewport.ToLogical(MouseY);",click)
        self.assertIn("GetResidentContextPanelHeight(ResidentViewport.Height)",click)
        self.assertLess(click.index("ResidentViewport.ToLogical(MouseX)"),click.index("GetResidentContextActionBounds("))

if __name__=="__main__":unittest.main()
