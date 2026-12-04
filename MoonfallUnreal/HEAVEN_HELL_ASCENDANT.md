# Heaven to Hell Ascendant
Standalone opt-in UE5 boss preview: set Arena.FeaturedDivineBossId to heaven_hell_ascendant and EnemyCount above zero. Original gods remain unchanged.
| Phase | HP | Appearance target | Signature |
|---|---|---|---|
| 1 Heavenly | >75% | muscular adult male, white wings, gold halo | Holy Judgment |
| 2 Infernal | >50–75% | red flame wings, burning crown | Hellfire Eruption |
| 3 Abyssal | >25–50% | violet cosmic wings and void crown | Void Rupture |
| 4 Infernal Abyssal | <=25% | hybrid red/violet wings, combined crown and energy | Hellvoid Command / Soul Cataclysm |
Transitions cancel pending attacks and reuse existing recovery, line-of-sight and damage handling. Large hits can skip phases; healing cannot rewind them. Each phase cycles three marked attacks; interrupted casts do not advance the sequence. Final form alternates caster-centered and locked-target circles across its three-move cycle. Bind the existing OnDivinePhaseEntered and OnDivineAttackTelegraphed hooks in a dedicated Blueprint for the visual targets. No binary art, rigged mesh, animation, regional placement or new status-effect system is included. Native UE5 validation is required.

## Expanded signatures
- Heavenly: Holy Judgment, Seraphic Nova, Radiant Spear.
- Infernal: Hellfire Eruption, Blood Nova, Infernal Crown.
- Abyssal: Void Rupture, Gravity Collapse, Abyssal Flame.
- Fusion: Hellvoid Command, Soul Cataclysm, Voidflame Rupture.
All are distinct radius, warning and damage profiles using the existing marked-area damage pipeline, not independent projectile or status-effect simulations.

The boss HUD displays the current form, four phase medallions, HP and named signature warnings. The first signature is ready on entering combat, and the initial phase presentation event is emitted at the end of BeginPlay. Existing three-phase HUDs retain their original numbering. Portable rules are now registered in the central sanitizer coverage gate.

## All divine transformations
| God | Phase 1 | Phase 2 | Phase 3 | Phase 4 |
|---|---|---|---|---|
| Z | Void Reaper | Astral Reaper | Void Sovereign | Eternal Void God |
| Nyra | Eclipse Queen | Lunar Ascendant | Crimson Eclipse | Eternal Eclipse Goddess |
| Morvella | Crimson Reaper | Soul Harvester | Crimson Ascendant | Goddess of Final Death |
All four identified divine bosses now use four health phases, form labels, existing material scalar bindings and spawn/transition Blueprint events. Z and Nyra gain distinct final-phase two-move rotations; their original signature IDs remain in phases 1–3. Morvella's authored combat/spawn integration is separate draft PR #1075; this change supplies shared transformation support only and does not spawn a duplicate or replace her signatures. Existing non-divine bosses retain three phases. The exact original art remains untouched; no new skeletal assets or montages were authored.
