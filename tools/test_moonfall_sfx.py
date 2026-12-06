"""Source contracts for shared audio. Does not replace native UE playback tests."""
import ast
import re
import unittest
from pathlib import Path
from generate_moonfall_sfx import PROFILES, RATE, render

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "MoonfallUnreal/Source/MoonfallUnreal"

class SfxTests(unittest.TestCase):
    def test_bank_matches_generator_and_importer(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        bank = source.split("const TCHAR* const CueNames[]={",1)[1].split("};",1)[0]
        self.assertEqual(set(re.findall(r'TEXT\("([^"]+)"\)',bank)), set(PROFILES))
        importer = ast.parse((ROOT / "MoonfallUnreal/Content/Python/import_moonfall_sfx.py").read_text())
        names = next(ast.literal_eval(node.value) for node in importer.body if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id=="names" for t in node.targets))
        self.assertEqual(set(names),set(PROFILES))
        for name,profile in PROFILES.items():
            data = render(name,profile)
            self.assertEqual(len(data),2*int(RATE*profile[0]))
            self.assertEqual(data,render(name,profile))
            self.assertTrue(any(data))
    def test_boss_music_tracks_independent_bounded_leases(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        self.assertIn("TMap<TWeakObjectPtr<AActor>,double> BossMusicLeases", header)
        self.assertNotIn("BossMusicSource;", header)
        for anchor in ("MaxBossMusicSources=16", "BossMusicLeaseSeconds=8.0",
                       "BossMusicLeases.Remove(Key);return;",
                       "BossMusicLeases.Remove(Oldest)", "BossMusicLeases.Reset()",
                       "Now>It.Value()", "Now<It.Value()-BossMusicLeaseSeconds",
                       "BossMusicLeases.Add(Key,Now+BossMusicLeaseSeconds)",
                       "HasActiveBossMusic(Now,Listener->GetActorLocation())"):
            self.assertIn(anchor, source)
        self.assertNotIn("BossMusicSource.Get()", source)

    def test_managed_audio_mute_clears_active_and_outgoing_layers(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        self.assertIn("static void StopManagedLayer(", header)
        helper = source.split("void UMoonfallSfxSubsystem::StopManagedLayer(", 1)[1].split("void UMoonfallSfxSubsystem::SetAmbienceVolume(", 1)[0]
        for anchor in ("Layer->Stop()", "Retiring->Stop()", "Layer=nullptr;Retiring=nullptr;Current=NAME_None;"):
            self.assertIn(anchor, helper)
        ambience = source.split("void UMoonfallSfxSubsystem::SetAmbienceVolume(", 1)[1].split("void UMoonfallSfxSubsystem::SetMusicVolume(", 1)[0]
        music = source.split("void UMoonfallSfxSubsystem::SetMusicVolume(", 1)[1].split("void UMoonfallSfxSubsystem::EmitDragonEvent(", 1)[0]
        for anchor in ("AmbienceVolume*MasterVolume<=0.f", "StopManagedLayer(RegionAmbience,RetiringRegionAmbience,RegionAmbienceCue)", "StopManagedLayer(WeatherAmbience,RetiringWeatherAmbience,WeatherAmbienceCue)", "NextAmbienceRefresh=-1.0"):
            self.assertIn(anchor, ambience)
        for anchor in ("MusicVolume*MasterVolume<=0.f", "StopManagedLayer(MusicLayer,RetiringMusic,MusicCue)", "NextAmbienceRefresh=-1.0"):
            self.assertIn(anchor, music)
        self.assertIn("if(Gain<=0.f)", source)
        self.assertNotIn("if(Gain<=0.f)Desired=NAME_None;", source)

    def test_water_transitions_and_local_feedback_filters(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        self.assertIn("int32 Priority; bool bLocal2D;", header)
        for anchor in ("const bool bWaterTransition=bSubmerged!=bListenerSubmerged",
                       "if(!bWaterTransition&&Now<NextAmbienceRefresh",
                       "const bool bFiltered=!bLocal2D&&(bListenerSubmerged||bListenerInDungeon)",
                       "Voice->SetLowPassFilterEnabled(bFiltered)",
                       "ApplySfxFilter(Voice,bLocal2D)",
                       "ApplySfxFilter(Entry.Component.Get(),Entry.bLocal2D)"):
            self.assertIn(anchor, source)
        self.assertNotIn("SetLowPassFilterEnabled(bListenerSubmerged||bListenerInDungeon)", source)

    def test_environmental_audio_crossfades_are_bounded(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        for name in ("RetiringRegionAmbience", "RetiringWeatherAmbience"):
            self.assertIn("TObjectPtr<UAudioComponent> " + name, header)
            self.assertIn(name + "->Stop()", source)
            self.assertIn(name + "->SetVolumeMultiplier", source)
        layer = source.split("void UMoonfallSfxSubsystem::UpdateAmbienceLayer(", 1)[1].split("void UMoonfallSfxSubsystem::UpdateMusicLayer(", 1)[0]
        for anchor in ("AmbienceFadeSeconds=.8f", "Retiring->Stop()", "Retiring=Layer",
                       "Retiring->FadeOut(AmbienceFadeSeconds,0.f)", "Layer->FadeIn(AmbienceFadeSeconds,1.f)",
                       "Layer=nullptr;Retiring=nullptr;Current=NAME_None;return;",
                       "if(bChanged)", "else Layer->Play()"):
            self.assertIn(anchor, layer)
        self.assertIn("UpdateAmbienceLayer(RegionAmbience,RetiringRegionAmbience", source)
        self.assertIn("UpdateAmbienceLayer(WeatherAmbience,RetiringWeatherAmbience", source)

    def test_dialogue_recording_watchdog(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        self.assertIn("bool IsDialogueExpired(double AudioNow) const;", header)
        for anchor in ("Recording->IsLooping()", "Recording->GetDuration()",
                       "World->GetAudioTimeSeconds()", "MaxDialogueSeconds=300.0",
                       "CompletionGraceSeconds=5.0", "AudioNow<DialogueStartedAt",
                       "AudioNow>=DialogueDeadline", "DialogueDeadline=AudioNow+WatchdogSeconds",
                       "IsDialogueExpired(World->GetAudioTimeSeconds()))ClearDialogue()"):
            self.assertIn(anchor, source)
        self.assertEqual(source.count("DialogueStartedAt=-1.0;DialogueDeadline=-1.0;"), 2)
        self.assertLess(source.index("Recording->IsLooping()"), source.index("CreateSound2D(World,Recording"))

    def test_dialogue_replacement_preserves_mix_until_new_voice_is_known(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        self.assertIn("void DetachDialogueVoice();", header)
        detach = source.split("void UMoonfallSfxSubsystem::DetachDialogueVoice(){", 1)[1].split("void UMoonfallSfxSubsystem::ClearDialogue(){", 1)[0]
        self.assertNotIn("RefreshDialogueMix()", detach)
        self.assertIn("Previous->OnAudioFinishedNative.RemoveAll(this)", detach)
        clear = source.split("void UMoonfallSfxSubsystem::ClearDialogue(){", 1)[1].split("void UMoonfallSfxSubsystem::OnDialogueFinished", 1)[0]
        self.assertIn("DetachDialogueVoice();", clear)
        self.assertIn("RefreshDialogueMix();", clear)
        play = source.split("void UMoonfallSfxSubsystem::PlayDialogue(", 1)[1].split("void UMoonfallSfxSubsystem::SetAmbienceVolume", 1)[0]
        self.assertNotIn("ClearDialogue();", play)
        self.assertLess(play.index("DetachDialogueVoice();"), play.index("CreateSound2D(World,Recording"))
        self.assertIn("RefreshDialogueMix();return;", play)
        self.assertTrue(play.strip().endswith("RefreshDialogueMix();\n}"))

    def test_dialogue_completion_is_component_scoped(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        self.assertIn("void OnDialogueFinished(UAudioComponent* FinishedVoice);", header)
        for anchor in ("FinishedVoice!=DialogueVoice.Get()", "Previous->OnAudioFinishedNative.RemoveAll(this)",
                       "Previous->Stop()", "DialogueVoice->OnAudioFinishedNative.AddUObject",
                       "DialogueVoice->Play()", "CreateSound2D(World,Recording",
                       "DialogueListener.Reset();DialogueSpeaker.Reset();"):
            self.assertIn(anchor, source)
        self.assertLess(source.index("Previous->OnAudioFinishedNative.RemoveAll(this)"),
                        source.index("Previous->Stop()"))
        self.assertLess(source.index("DialogueVoice->OnAudioFinishedNative.AddUObject"),
                        source.index("DialogueVoice->Play()"))
        self.assertNotIn("SpawnSound2D(World,Recording", source)

    def test_dialogue_mix_ducks_background_not_combat(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        for anchor in ("bDialogueMixActive?.45f:1.f", "bDialogueMixActive?.60f:1.f",
                       "bDialogueMixActive&&Priority==0?.50f:1.f"):
            self.assertIn(anchor, header)
        for anchor in ("DialogueVoice->IsPlaying()", "DialogueVolume*MasterVolume>0.f",
                       "if(bDesired==bDialogueMixActive)return", "bDialogueMixActive=bDesired",
                       "MasterVolume*SfxVolume*DialogueSfxGain(Entry.Priority)",
                       "SfxVolume*MasterVolume*DialogueSfxGain(Priority)",
                       "MusicVolume*MasterVolume*DialogueMusicGain()",
                       "AmbienceVolume*MasterVolume*DialogueAmbienceGain()",
                       "DialogueVoice=nullptr;DialogueListener.Reset();DialogueSpeaker.Reset();\n RefreshDialogueMix();"):
            self.assertIn(anchor, source)

    def test_audio_start_budget_is_rolling(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        self.assertIn("TArray<double> RecentStarts", header)
        self.assertNotIn("WindowStart", header)
        for anchor in ("Now<LastBudgetTime", "RecentStarts.Reset()",
                       "Now-StartedAt>=WindowSeconds",
                       "const int32 WindowCount=RecentStarts.Num()",
                       "WindowCount>=MaxStartsPerWindow", "WindowCount>=StartLimit",
                       "RecentStarts.Add(Now)"):
            self.assertIn(anchor, source)
        self.assertEqual(source.count("RecentStarts.Add(Now)"), 1)
        self.assertLess(source.index("if(IsValid(Voice)){", source.index("void UMoonfallSfxSubsystem::Play(")),
                        source.index("RecentStarts.Add(Now)"))

    def test_critical_audio_can_reclaim_lower_priority_voice(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        self.assertIn("TArray<FActiveSfxVoice> ActiveSfx", header)
        for anchor in ("int32 LowestPriority=2", "ActiveSfx[Index].Priority<LowestPriority",
                       "if(LowestPriority==0)break", "if(Victim==INDEX_NONE)return false",
                       "ActiveSfx.RemoveAt(Victim)", "if(auto* Voice=Component.Get())Voice->Stop()",
                       "ActiveSfx.Num()>=32&&(!bCritical||!ReserveCriticalVoice())",
                       "ActiveSfx.Add(FActiveSfxVoice{TWeakObjectPtr<UAudioComponent>(Voice),Priority,bLocal2D})",
                       "WindowCount>=MaxStartsPerWindow"):
            self.assertIn(anchor, source)
        self.assertNotIn("Entry:ActiveSfx)if(auto* Voice=Entry.Get()", source)

    def test_critical_audio_dedupe_is_actor_local(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        header = (SRC / "MoonfallSfxSubsystem.h").read_text()
        self.assertIn("TArray<FRecentCriticalCue> RecentCriticalCues", header)
        for anchor in ("const bool bCritical=Priority==2",
                       "Entry.Source.Get()==Source&&Entry.Cue==Cue",
                       "Now-Entry.StartedAt>=CueInterval",
                       "Now<Entry.StartedAt", "!Entry.Source.IsValid()",
                       "RecentCriticalCues.Num()>=MaxStartsPerWindow",
                       "RecentCriticalCues.Reset()", "else LastCueAt.Add(Cue,Now)",
                       "WindowCount>=MaxStartsPerWindow", "ActiveSfx.Num()>=32"):
            self.assertIn(anchor, source)
        self.assertNotIn("ActiveSfx.Add(Voice);LastCueAt.Add(Cue,Now)", source)

    def test_budget_and_commit_hooks(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        for anchor in ("MaxStartsPerWindow=16","WindowCount>=MaxStartsPerWindow","CueInterval=.075","NM_DedicatedServer","SfxVolume<=0.f","Position.ContainsNaN()","IsLocallyControlled()"):
            self.assertIn(anchor,source)
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        self.assertIn('Stamina = FMath::Clamp(Stamina - Cost, 0.f, MaxStamina);\n UMoonfallSfxSubsystem::Emit',hero)
        self.assertIn('Mana -= Costs[School] * Multiplier;\n UMoonfallSfxSubsystem::Emit',hero)
        enemy = (SRC / "MoonfallEnemy.cpp").read_text()
        self.assertIn('if (ActualDamage <= 0.f) return;\n  if(!bPeriodicDamageHit)UMoonfallSfxSubsystem::Emit',enemy)
        self.assertNotIn("bReduceMotion",source)

    def test_world_audio_event_anchors(self):
        enemy = (SRC / "MoonfallEnemy.cpp").read_text()
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        npc = (SRC / "MoonfallWorldNPC.cpp").read_text()
        for cue in ("EnemyTell","BossTell","BossPhase","DivineRelease","AquaticTell","AquaticAttack"):
            self.assertIn('TEXT("' + cue + '")', enemy)
        for cue in ("WaterEnter","WaterExit","WaterDive","WaterSurface","ShrineActivate"):
            self.assertIn('TEXT("' + cue + '")', hero)
        for cue in ("ForgeWork","KitchenWork","TavernServe","TavernEat","TavernDrink"):
            self.assertIn('TEXT("' + cue + '")', npc)
        self.assertIn("if(bForgeWork)UMoonfallSfxSubsystem::Emit", npc)
        self.assertEqual(len(PROFILES),118)

    def test_exploration_footsteps_and_audio_option(self):
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        options = (SRC / "MoonfallPerformanceAudit.h").read_text()
        step = hero.split("void AMoonfallHeroPawn::RefreshFootstepAudio(",1)[1].split("void AMoonfallHeroPawn::TickPlayerPhysique(",1)[0]
        for anchor in ("Movement->IsMovingOnGround()", "!bWaterSwimming", "Travel>300.0",
                       "FootstepDistance<Stride", "Query.bReturnPhysicalMaterial=true",
                       "FootstepMaterialCues.Find", "StepGeneric", "StepStone", "StepWood",
                       "StepGrass", "StepSand", "StepSnow", "StepMetal"):
            self.assertIn(anchor,step)
        self.assertLess(step.index("FootstepDistance<Stride"),step.index("LineTraceSingleByChannel"))
        self.assertIn("RefreshFootstepAudio(bSprinting);",hero)
        self.assertIn("OptionCount=14;",options)
        self.assertIn("OptionsSelection==9",hero)
        self.assertIn('TEXT("SfxVolume")',hero)
        self.assertIn('TEXT("SFX volume")',hud)
        self.assertNotIn("bReduceMotion",step)

    def test_regional_ambience_layers(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        dungeon = (SRC / "MoonfallDungeonLayout.cpp").read_text()
        for anchor in ("StopAmbience()", "NextAmbienceRefresh=Now+.5", "RegionFromWorldX",
                       "WeatherFor(Region,Phase(Now,360.f))", "AmbUnderwater",
                       "UpdateAmbienceLayer(RegionAmbience", "UpdateAmbienceLayer(WeatherAmbience",
                       "Layer->IsPlaying()", "SfxVolume<=0.f"):
            self.assertIn(anchor,source)
        self.assertIn("Audio->RefreshAmbience(this,bWaterSubmerged",hero)
        self.assertIn('TEXT("DungeonEntry")',dungeon)
        self.assertIn('TEXT("DungeonChamber")',dungeon)
        self.assertNotIn("SetTimer(",source)
        self.assertEqual(len(PROFILES),118)

    def test_adaptive_music_channels(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        for anchor in ("BossMusicLeases.Add(Key,Now+BossMusicLeaseSeconds)", "bBossActive?", "bCombat?", "MusicSanctuary",
                       "UpdateMusicLayer(DesiredMusic)", "Gain*ChannelVolume",
                       "SetMusicVolume", "SetAmbienceVolume"):
            self.assertIn(anchor,source)
        self.assertIn("OptionsSelection==10||OptionsSelection==11",hero)
        self.assertIn('TEXT("Music volume")',hud)
        self.assertIn('TEXT("Ambience volume")',hud)
        self.assertEqual(len(PROFILES),118)

    def test_master_gain_and_bounded_crossfade(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        for anchor in ("MasterVolume*SfxVolume", "ActiveSfx.Num()>=32",
                       "ActiveSfx.RemoveAll", "RetiringMusic->FadeOut(FadeSeconds,0.f)",
                       "MusicLayer->FadeIn(FadeSeconds,1.f)", "RetiringMusic->Stop()",
                       "MasterVolume<=0.f", "MusicVolume*MasterVolume"):
            self.assertIn(anchor,source)
        self.assertIn("OptionsSelection==12",hero)
        self.assertIn('TEXT("Master volume")',hud)
        config = (ROOT / "MoonfallUnreal/Config/DefaultGame.ini").read_text()
        self.assertIn('DirectoriesToAlwaysCook=(Path="/Game/MoonfallAudio/SFX")',config)

    def test_dungeon_acoustic_context_and_filters(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        dungeon = (SRC / "MoonfallDungeonLayout.cpp").read_text()
        for anchor in ("AcousticDungeons.Num()<64", "InverseTransformPosition(Position)",
                       "Local.X>=260.0", "Local.Z>=-40.0", "bListenerSubmerged?950.f:7800.f",
                       "SetLowPassFilterEnabled", "UpdateSfxFilters()", "AmbDungeon", "MusicDungeon",
                       "!bSubmerged&&!bDungeon", "bDungeon!=bListenerInDungeon"):
            self.assertIn(anchor,source)
        self.assertIn("Audio->RegisterDungeon(this)",dungeon)
        self.assertIn("Audio->UnregisterDungeon(this)",dungeon)
        self.assertNotIn("TActorIterator",source)
        self.assertEqual(len(PROFILES),118)

    def test_native_reverb_and_occlusion_lifecycle(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        for anchor in ("Attenuation.bEnableOcclusion=true", "OcclusionTraceChannel=ECC_Visibility",
                       "OcclusionLowPassFilterFrequency=1800.f", "Attenuation.bEnableReverbSend=true",
                       "DungeonReverb->DecayTime=2.6f", "UnderwaterReverb->DecayTime=1.2f",
                       "ActivateReverbEffect(World,Effect", "DeactivateReverbEffect(GetWorld()",
                       "if(Desired==ActiveReverbMode)return", "if(Desired==0){ClearReverb();return;}",
                       "UpdateSfxFilters();RefreshReverb();"):
            self.assertIn(anchor,source)
        stop = source.split("void UMoonfallSfxSubsystem::StopAmbience(){",1)[1].split("void UMoonfallSfxSubsystem::UpdateAmbienceLayer(",1)[0]
        self.assertIn("ClearReverb();",stop)
        self.assertIn("RetiringMusic->Stop()",stop)
        self.assertNotIn("SetTimer(",source)

    def test_creature_event_bank(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        enemy = (SRC / "MoonfallEnemy.cpp").read_text()
        for cue in ("AquaticBite","AquaticRam","AquaticShock","AquaticLunge","AquaticRazor","AquaticCrush",
                    "RangedTell","CasterTell","WardTell","HealTell"):
            self.assertIn('TEXT("' + cue + '")',enemy)
        bridge = source.split("void UMoonfallSfxSubsystem::EmitDragonEvent(",1)[1].split("void UMoonfallSfxSubsystem::Emit(",1)[0]
        for cue in ("DragonRoar","DragonBreath","DragonWingbeat","DragonTakeoff","DragonLand","DragonBite","DragonFeed","DragonDefeat"):
            self.assertIn('TEXT("' + cue + '")',bridge)
        self.assertIn("Dragon->GetWorld()!=GetWorld()",bridge)
        self.assertIn("if(Cue==Name)",bridge)
        self.assertIn("AquaticProfileId<UE_ARRAY_COUNT(AquaticCues)",enemy)
        self.assertEqual(len(PROFILES),118)

    def test_priority_reservations_and_living_world_audio(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        npc = (SRC / "MoonfallWorldNPC.cpp").read_text()
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        for anchor in ("int32 CuePriority(FName Cue)", "Priority==2?MaxStartsPerWindow:Priority==1?12:8",
                       "Priority==2?32:Priority==1?28:20", "WindowCount>=StartLimit",
                       "ActiveSfx.Num()>=VoiceLimit"):
            self.assertIn(anchor,source)
        for cue in ("NpcPrepare","NpcLinen","NpcWelcome","NpcRead","NpcHandcraft","NpcGarden",
                    "NpcMusic","NpcTrade","NpcSocial"):
            self.assertIn('TEXT("' + cue + '")',npc)
        for cue in ("PlayerMeal","PlayerDrink","PlayerRest","CraftSuccess","LevelUp","QuestComplete","EquipSuccess"):
            self.assertIn('TEXT("' + cue + '")',hero)
        self.assertIn('if(bSucceeded)UMoonfallSfxSubsystem::Emit(this,FName(TEXT("QuestComplete"))',hero)
        self.assertEqual(len(PROFILES),118)

    def test_resident_recorded_dialogue_channel(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        npc = (SRC / "MoonfallWorldNPC.cpp").read_text()
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        for anchor in ("void UMoonfallSfxSubsystem::PlayDialogue", "ClearDialogue();",
                       "Listener->IsLocallyControlled()", "Speaker->GetWorld()!=World",
                       "DialogueVolume*MasterVolume", "DialogueSpeaker.IsValid()",
                       "SetDialogueVolume(DialogueVolume)"):
            self.assertIn(anchor,source)
        self.assertIn("DialogueRecordings.Find(SpokenText)",npc)
        self.assertIn("FindDialogueRecording(Reaction.ToString())",npc)
        self.assertIn("FindDialogueRecording(ResidentFeedbackMessage)",hero)
        self.assertIn("Audio->StopDialogue(this)",hero)
        self.assertIn("OptionsSelection==13",hero)
        self.assertIn('TEXT("Dialogue volume")',hud)

    def test_native_audio_preparation_precedes_cooking(self):
        build = ROOT / "MoonfallUnreal/Build"
        script = (build / "Prepare-AudioBank.py").read_text()
        shell = (build / "Prepare-AudioBank.ps1").read_text()
        local = (build / "Build-Windows.ps1").read_text()
        ast.parse(script)
        for anchor in ("TemporaryDirectory", "runpy.run_path", "set(expected) != generated",
                       "unreal.SoundBase", "receipt.write_text"):
            self.assertIn(anchor,script)
        for anchor in ("MOONFALL_AUDIO_RECEIPT", "Unreal audio validation receipt missing",
                       "DirectoriesToAlwaysCook", "Missing or empty audio asset"):
            self.assertIn(anchor,shell)
        self.assertLess(local.index("if ($CompileOnly) {"),local.index("Prepare-AudioBank.ps1"))
        self.assertLess(local.index("Prepare-AudioBank.ps1"),local.index("BuildCookRun"))
        for name in ("unreal-windows-build.yml","unreal-hosted-windows.yml"):
            workflow = (ROOT / ".github/workflows" / name).read_text()
            self.assertLess(workflow.index("Prepare-AudioBank.ps1"),workflow.index("BuildCookRun"))

    def test_packaged_audio_runtime_receipt(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        smoke = (ROOT / "MoonfallUnreal/Build/Test-PackagedGame.ps1").read_text()
        local = (ROOT / "MoonfallUnreal/Build/Build-Windows.ps1").read_text()
        workflow = (ROOT / ".github/workflows/unreal-windows-build.yml").read_text()
        for anchor in ("Expected=UE_ARRAY_COUNT(CueNames)", "Loaded=Bank.Num()",
                       'TEXT("MoonfallAudioAudit=")', "FPaths::IsRelative(ReceiptPath)",
                       "FFileHelper::SaveStringToFile"):
            self.assertIn(anchor,source)
        for anchor in ("[switch]$RequireAudioBank", "NewGuid()", "-MoonfallAudioAudit=",
                       "did not produce an audio bank runtime receipt",
                       "$audit.loaded -ne $audit.expected", "Remove-Item -LiteralPath $receipt"):
            self.assertIn(anchor,smoke)
        self.assertLess(source.index("Bank.Add(FName(Name),Sound)"),
                        source.index("Loaded=Bank.Num()"))
        self.assertIn("-GraphicsRHI DX12 -ObservationSeconds 30 -RequireAudioBank",local)
        self.assertIn("-GraphicsRHI DX11 -ObservationSeconds 30 -RequireAudioBank",local)
        self.assertGreaterEqual(workflow.count("-RequireAudioBank"),2)

    def test_elemental_dragon_variants(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        for family in ("Fire","Frost","Storm","Void","Celestial","Nature","Stone","Water"):
            for event in ("Roar","Breath"):
                self.assertIn("Dragon"+event+family,PROFILES)
        for anchor in ("Family<UE_ARRAY_COUNT(Families)", "Bank.Find(Key)",
                       "uint32(Identity)%25u", "Play(Dragon,Cue,Dragon->GetActorLocation(),false,Variant,Pitch)",
                       "FMath::Clamp(Pitch,.75f,1.25f)"):
            self.assertIn(anchor,source)
        self.assertEqual(len(PROFILES),118)

    def test_cross_system_presentation_and_options(self):
        source = (SRC / "MoonfallSfxSubsystem.cpp").read_text()
        npc = (SRC / "MoonfallWorldNPC.cpp").read_text()
        hero = (SRC / "MoonfallHeroPawn.cpp").read_text()
        hud = (SRC / "MoonfallCombatHUD.cpp").read_text()
        options = (SRC / "MoonfallPerformanceAudit.h").read_text()
        self.assertIn("TrackBossMusic(Dragon,Cue,Dragon->GetActorLocation())",source)
        self.assertIn("Audio->TrackBossMusic(Source,Cue,Position)",source)
        self.assertIn('Cue==FName(TEXT("DragonDefeat"))',source)
        self.assertIn('DesiredCue==FName(TEXT("Inn.Clean"))',npc)
        self.assertIn('DesiredCue==FName(TEXT("Resident.Story"))',npc)
        self.assertIn("OptionsPerPage=7",options)
        self.assertIn("OptionsPageStart(Hero->OptionsSelection)",hud)
        self.assertIn("OptionsPageStart(OptionsSelection)",hero)
        self.assertIn("VisibleRow>=0 && VisibleRow<PageRows",hero)

if __name__ == "__main__":
    unittest.main()
