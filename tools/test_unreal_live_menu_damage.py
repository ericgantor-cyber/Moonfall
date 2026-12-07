"""UE5 regression checks: real-damage feedback in live menus and safe talent defeat cleanup.

Source tests cannot substitute for native UE5 Windows compilation/playtesting.
"""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "MoonfallUnreal/Source/MoonfallUnreal"
cpp = (SRC / "MoonfallHeroPawn.cpp").read_text(encoding="utf-8")
header = (SRC / "MoonfallHeroPawn.h").read_text(encoding="utf-8")
hud = (SRC / "MoonfallCombatHUD.cpp").read_text(encoding="utf-8")

damage_start = cpp.index("void AMoonfallHeroPawn::ApplyMoonfallDamage(float Amount) {")
damage_end = cpp.index("void AMoonfallHeroPawn::CycleGraphicsQuality()", damage_start)
damage = cpp[damage_start:damage_end]
real_start = damage.index("if (DamageTaken > 0.f) {")
defeat_start = damage.index("if (Health <= 0.f) {", real_start)
injury = damage[real_start:defeat_start]
defeat = damage[defeat_start:]

# Only actual HP loss can trigger a red menu hit cue, not misses, parries or
# pure stamina-block damage.
assert 'float LastRealDamageAt = -100.f;' in header
assert 'LastRealDamageAt = Now;' in injury
assert 'LastRealDamageAt = Now;' not in damage[:real_start]
assert injury.index('LastRealDamageAt = Now;') < injury.index('SwordBuffer.Clear();')
for state in (
    "bTalentWebOpen = false;",
    "bTalentRespecArmed = false;",
):
    assert state in defeat, ("defeat", state)
assert defeat.index("bTalentWebOpen = false;") < defeat.index("bInventoryOpen = false;")
assert 'PC->bShowMouseCursor = false;' in defeat

# Defeat callbacks may synchronously respawn or destroy the pawn. Do not
# clear the replacement gameplay state or publish health on a destroyed actor.
defeat_guard = "if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||Health>0.f)return;"
assert defeat.count(defeat_guard) == 2
assert defeat.index("CloseResidentContext();") < defeat.index(defeat_guard) < defeat.index("WaterVerticalIntent = 0;")
assert defeat.index("ClearRingNavigationFocus();") < defeat.index("CloseInventorySearch();")
assert defeat.index("ClearRingPointerDrag();") < defeat.index("CloseInventorySearch();")
assert defeat.index("CloseInventorySearch();") < defeat.rindex(defeat_guard)
assert re.search(r"OnDamageImpact\(DamageTaken\);[\s\S]*?if\(IsValid\(this\)&&!IsActorBeingDestroyed\(\)&&GetWorld\(\)\)\s+OnHealthChanged", defeat)

respawn_start = cpp.index("void AMoonfallHeroPawn::RespawnAtCheckpoint()")
respawn_end = cpp.index("\n}", respawn_start)
respawn = cpp[respawn_start:respawn_end]
for state in (
    "bTalentWebOpen = false;",
    "bTalentRespecArmed = false;",
):
    assert state in respawn, ("respawn", state)
assert respawn.index("bTalentWebOpen = false;") < respawn.index("LoadWorldProgress()")
for segment in (defeat, respawn):
    assert "bQuestLogOpen = false;" in segment
    assert "QuestLogSelection = 0;" in segment

# Forced checkpoint recovery must clear modal ownership without invoking
# a toggle that another open panel can block.
recovery_guard = "if(!IsValid(this)||IsActorBeingDestroyed()||!GetWorld()||!FMath::IsFinite(Health)||Health<=0.f)return;"
assert recovery_guard in respawn
cleanup = respawn.split(recovery_guard, 1)[1].split("ReconcileMasteryOrbOverlaps();", 1)[0]
for state in ("bInventoryOpen=false", "bOptionsOpen=false", "bAtlasOpen=false",
              "bCharacterStatsOpen=false", "bCharacterRacePageOpen=false",
              "bCharacterRepPageOpen=false", "bCharacterProfessionsPageOpen=false",
              "bSpellBookOpen=false", "bQuestLogOpen = false", "bCelestialWaitOpen=false",
              "bInventoryScrollbarDragging=false", "ClearRingNavigationFocus()",
              "ClearRingPointerDrag()", "CloseInventorySearch()", "CloseResidentContext()",
              "SetInputMode(FInputModeGameOnly())", "PC->bShowMouseCursor=false"):
    assert state in cleanup, state
assert cleanup.index("bInventoryOpen=false") < cleanup.index("CloseInventorySearch()")
assert cleanup.index("CloseResidentContext()") < cleanup.index("if(!IsValid(this)")
assert "if (bInventoryOpen) ToggleInventory();" not in respawn
assert respawn.index("if (!LoadWorldProgress())") < respawn.index(recovery_guard)
loader = cpp.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1].split("void AMoonfallHeroPawn::RespawnAtCheckpoint()", 1)[0]
assert "if(!CanFinishRestore())return false;" in loader
assert loader.index("if(!CanFinishRestore())return false;",loader.index("OnHealthChanged(Health, MaxHealth);")) < loader.index("ReconcileMasteryOrbOverlaps();")
assert "return CanFinishRestore();" in loader

# The hostile world is NEVER paused by browsing a menu. All menu variants
# receive the cue, but only for a brief finite-time window.
ui_start = hud.index("const bool bLiveMenuOpen =")
ui_end = hud.index("if (Hero->bTalentWebOpen) {", ui_start)
overlay = hud[ui_start:ui_end]
for modal in (
    "bTalentWebOpen", "bOptionsOpen", "bInventoryOpen",
    "bAtlasOpen", "bResidentContextOpen",
):
    assert f"Hero->{modal}" in overlay, modal
assert 'FMath::IsFinite(Hero->LastRealDamageAt)' in overlay
assert 'FMath::IsFinite(Age) && Age>=0.f && Age<0.8f' in overlay
assert "Hero->bReduceMotion ? 0.12f" in overlay
assert 'DrawRect(HitRed,0.f,0.f,Canvas->SizeX,Canvas->SizeY);' in overlay
assert "Canvas->SizeY-Border" in overlay and "Canvas->SizeX-Border" in overlay
assert "SetGamePaused(" not in overlay
assert overlay.index("const bool bLiveMenuOpen") < overlay.index("DrawRect(HitRed")
# The HUD is painter-ordered. A cue drawn before an opaque modal disappears.
# Every modal exit, including tiny-window fallbacks, MUST draw the cue on top.
assert hud.index("const auto DrawLiveMenuHitCue = [this, Hero]() {") < hud.index("if (Hero->bTalentWebOpen) {")
sections = (
    ("talents", " if (Hero->bTalentWebOpen) {", " // Native Canvas resident menu.", 2),
    ("NPC conversation", " // Native Canvas resident menu.", " if (Hero->bAtlasOpen) {", 2),
    ("atlas and quest log", " if (Hero->bAtlasOpen) {", " if (Hero->bOptionsOpen) {", 4),
    ("options", " if (Hero->bOptionsOpen) {", " if (Hero->bInventoryOpen) {", 3),
    ("inventory, sheet, spellbook", " if (Hero->bInventoryOpen) {", " // Reuse a single world scan", 4),
)
for name, begin_marker, end_marker, expected in sections:
    begin = hud.index(begin_marker, hud.index("const auto DrawLiveMenuHitCue"))
    end = hud.index(end_marker, begin)
    part = hud[begin:end]
    completed = re.findall(r"(?m)^( {2,4})DrawLiveMenuHitCue\(\);\n\1return;$", part)
    # Inventory includes an unrelated early return in its local
    # ReadOwnedGear decoder lambda (four-space indentation). It is not
    # an exit from DrawHUD; panel-level exits here are two/three spaces.
    return_indent = r" {2,3}" if name == "inventory, sheet, spellbook" else r" {2,4}"
    returns = re.findall(r"(?m)^" + return_indent + r"return;$", part)
    assert len(returns) == len(completed) == expected, (name, len(returns), len(completed))

# End-to-end source contract: the visible red menu damage cue must be
# reachable from actual hostile AI. Menus are not an attack-cancelling gate.
enemy = (SRC / "MoonfallEnemy.cpp").read_text(encoding="utf-8")
tick = enemy.split("void AMoonfallEnemy::Tick(float DeltaSeconds)", 1)[1]
guard = tick.split("// The hostile world stays live while any player menu is open:", 1)[1].split(
    "// A corrupt nonfinite windup", 1
)[0]
assert "Hero->Health <= 0.f" in guard
assert "!Hero->IsPlayerControlled()" in guard
for menu in ("bTalentWebOpen", "bOptionsOpen", "bInventoryOpen",
             "bAtlasOpen", "bCharacterStatsOpen", "bResidentContextOpen",
             "FocusedResident.IsValid()"):
    assert f"Hero->{menu}" not in guard, menu
# Real attack dispatch remains in the same enemy Tick after the guard.
assert tick.index("// A corrupt nonfinite windup") < tick.index("Hero->ApplyMoonfallDamageFrom(")
assert "CancelDivineSignature();" in guard
assert "WindupEndsAt = -1.f;" in guard

print("UE5 live menus: hostile AI, red hit feedback and lethal talent cleanup source checks passed.")
