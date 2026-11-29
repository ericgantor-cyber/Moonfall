# Moonfall UE5 combat feedback: implementation and QA

## Current source contract

Confirmed HP-damaging sword and spell hits share the existing spring-arm camera response. No offensive impulse is earned for a miss, absorbed hit, invalid damage or invalid combo stage. The portable MoonfallImpactFeedback policy caps each addition at 10 camera-arm units, caps the accumulated offset at 24, and enforces a 90 ms minimum interval. Combo milestones 4, 8 and 12, boss hits and killing blows affect weight, not damage. Invalid clocks and offsets are handled without adding actors or per-frame scans.

Reduce Motion suppresses camera feedback. The shared call also gates offensive feedback on the options, inventory, Atlas, talent, resident, spellbook and character panels, focused resident, and invalid or defeated hero. Existing camera interpolation handles decay and zoom. Defeat and respawn reset transient state.

## Spell presentation

Five hostile schools and one healing school use the existing cast authority. A real hostile HP hit captures its original impact point, origin, damage, critical flag and killing-blow flag. Spell mana and applicable hand cooldowns commit before the combo notification and optional impact presentation. Healing, misses and absorbed hits do not generate a hostile impact cue.

Optional Niagara systems are selected by school. The native presentation path limits active effects to four per caster and removes a looping component after two seconds; dedicated servers and Reduce Motion skip the authored and debug fallback visuals. When an authored effect is unavailable, the existing brief debug sphere and trace can provide a fallback. The Blueprint OnSpellImpact event receives captured hit data; Blueprint authors must also respect accessibility settings when implementing their own effects. OnSpellCast is separate and dual casts can notify both hands.

These are source-level contracts, not confirmation that production Niagara or audio assets have been connected or that the game runs on Windows.

## Verification

Existing portable C++ tests: tools/test_unreal_impact_feedback.cpp. Existing source integration checks: tools/check_unreal_source.py, including shared sword/spell feedback, committed spell impact presentation, and camera reset/clamp contracts. Do not duplicate these suites or restore obsolete assertions requiring effects before mana commits.

Outstanding native UE5.4 Windows checks:
1. Compare real HP hits, misses, absorbed hits, healing and dual casts.
2. Exercise combo stages 4/8/12, bosses and lethal hits.
3. Check 30/60/120 FPS camera smoothing and mouse-wheel zoom.
4. Toggle Reduce Motion mid-combat; inspect Blueprint-authored effects separately.
5. Open each gameplay panel, test defeat and respawn, and verify input responsiveness.
6. Exercise missing or looping Niagara effects, the four-component budget, dedicated-server suppression and the brief fallback.
7. Confirm existing Z and Nyra artwork, save compatibility and original damage behavior remain unchanged.
8. Measure performance and accessibility in an actual packaged Windows build.

Native compilation and packaged gameplay remain unverified. This guide does not establish AAA production quality or release readiness.
