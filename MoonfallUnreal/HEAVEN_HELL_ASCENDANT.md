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
