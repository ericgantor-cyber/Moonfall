# Dom the Hell King

Heaven-to-Hell is Dom's four-form transformation, not his canonical name. The stable encounter ID `heaven_hell_ascendant` remains unchanged.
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

### Divine presentation profiles
All 16 forms have individual RGB accents and normalized wing/crown/aura intensities. The boss HUD applies the form accent to its frame and HP fill and shows a fixed, non-flashing transformation label during recovery. Optional rig material scalar bindings Divine.Wings, Divine.Crown and Divine.Aura are refreshed using the existing 250 ms resource cadence; no art, mesh, hitbox or collision is replaced. Artists must bind real materials and author wing/crown geometry and animation for these values to affect character appearance. The HUD accents work independently of those assets.

### Transformation transitions
Each of the 16 forms exposes a unique Blueprint-readable cue identifier via GetDivineTransformationCue. Existing phase-entry events remain the animation dispatch point; the engine does not auto-play unauthored montages. Wing, crown and aura bindings blend from the previous form over the existing recovery window (reduced motion selects the final values immediately). The HUD displays non-flashing transformation progress and yields to attack warnings. This is a cosmetic clock, not a new invulnerability or combat mechanic. Real geometry and animation assets still require authoring.

### Native world aura fallback
Recognized gods receive one shadowless movable point light, attached to the existing body without changing its mesh. It uses each phase's color, smoothly interpolated intensity (250–1250 lumens) and attenuation radius (180–400 cm). The light is visible only for a living god within 30 m of the active hero, hides on defeat or invalid targets, and never allocates on ordinary foes or dedicated servers. Existing AI ticks refresh the light; no new timers or collision. Reduced motion switches straight to the destination form. This is lighting only, not the actual wings, crowns, models or an attack area. Native UE5 and packaged rendering validation remain required.

### Native circular signature tell
Z, Nyra and the Ascendant now build one hidden 32-segment instanced-mesh ring at spawn using the existing basic cue mesh. On a committed circular attack, the ring is positioned at the locked target/caster center and scaled to the actual radius; it hides before resolution, cancellation, defeat or invalid actor state. No per-cast geometry allocation, collision, nav effects, flashing or new timer. The marker uses the existing debug vertical offset and is a flat-arena fallback, not terrain-conforming VFX; verify readability in cooked builds. Morvella is excluded because her separate authored attacks have noncircular footprints. Her cue art needs to follow PR #1075's footprint system.

### Phase combat tuning
All four god identities have separate melee damage, ordinary attack recovery and minimum warning profiles. Z reaches +20% ordinary melee damage at phase four, Nyra reaches 18% shorter ordinary recovery, Morvella reaches +18% melee damage with longer readable tells, and the Ascendant reaches +15% melee damage and 12% shorter recovery. Existing signature damage, warning and base recovery are unchanged. The hard 0.65-second recovery floor, additional heavy-hit recovery and existing stagger deadlines remain enforced. Synchronous signature-resolution callbacks now revalidate both actors before damage proceeds. Morvella still requires her separate encounter integration.

### Z and Nyra additional phase signatures
Every third completed signature uses an additional form-specific attack. Z: Astral Spear, Starless Nova, Void Sovereignty, Cosmic Oblivion. Nyra: Moonlight Brand, Lunar Crescent, Crimson Moonfall, Eclipse Apotheosis. These are eight new committed circular damage profiles with independent centers, radii, warnings and damage; they reuse the current world marker and HUD. Interruptions do not advance the completed-cast counter. Original signatures remain available. Names describe the visual theme, not new projectile or status-effect implementations. Morvella is unchanged pending integration of her separate authored footprints.

### Annular signatures
Six existing caster-centered signatures now deal damage in an annulus instead of a solid disk: Infernal Crown, Voidflame Rupture, Starless Nova, Cosmic Oblivion, Lunar Crescent and Eclipse Apotheosis. Their inner safe region occupies 38–45% of the outer radius. Two reusable native boundary meshes show both edges; the same committed radii drive hit testing. All other signatures retain solid-circle geometry. The HUD labels ring attacks; Blueprint effects can read GetDivineSignatureInnerRadius. Invalid radius or distance fails closed. Morvella's separately authored footprints are not replaced; PR #1075 currently conflicts with its base and must be reconciled before integration.

### The Gate of Damnation — dedicated realm preset
The Ascendant now has a separate arena preset, not a new mainland province. In a dedicated level, set FeaturedDivineBossId to heaven_hell_ascendant and place the player start near local (0,-1150,120). The arena builds a closed 36 m square floor, fixed cover, eight pillars, four phase-driven lights and one stage sign, with exactly one deferred divine boss and no mainland NPCs/roads. Its four themes are The Shattered Heavens, Infernal Descent, Abyssal Dominion and The Throne of Damnation. Final lighting combines red and purple. No collision moves during transformations. This is an opt-in native prototype: no packaged level, campaign portal, return travel, save/quest gate, loot integration or authored environment art yet. Do not set the main campaign arena to this preset. Original gods' locations and artwork are unchanged.

### Realm scenery and victory presentation
Four prebuilt instanced groups (24 pieces each, 96 total) change the realm silhouette at phase boundaries: suspended cathedral rings, infernal spikes, fractured void slabs, and a hybrid crown of ruins. Pieces are noncolliding, shadowless and above the combat floor. Only one group is visible at a time; no per-phase actor spawning or tick. The final kill triggers a once-only local victory presentation, hides the supernatural scenery and settles the lighting. This is not persistent victory tracking or a reward grant; those and campaign travel remain outstanding. Geometry is a primitive fallback, not finished environment art.

### Optional same-world portal interface
The dedicated realm exposes TryEnterDamnation and TryLeaveDamnation for explicit Blueprint interactions. Configure separate mainland entrance and safe return anchors in the same loaded world, at least 40 m from the realm arrival. The player must be within 2.5 m of the appropriate approach, grounded, alive, outside combat, in standalone play, and not using a conflicting modal/save action. Landing resolves static walkable floor, rejects water and blocked capsule space, and stops movement after checked teleport. The return works before or after victory when out of combat; new entry is blocked after local victory. No cross-map travel, automatic portal placement, new input binding, save persistence or legendary rewards are implemented. Native testing remains required, including authored level/anchor setup and campaign game mode compatibility.

### Persistent victory and completion salvage
Optional versioned victory fields default to undefeated on old saves. Unknown victory subrecord versions block writes. Confirmed realm defeat attempts one atomic save of the victory and 250 salvage (subject to the existing cap); a failed save rolls back both and can be retried at the return portal without trapping the player. Portal travel reconciles loaded victory before entry, removing the redundant boss without combat rewards. The equipment schema version is unchanged because these are additive tagged properties with an independent version; older builds may drop the new record if they rewrite the slot. Campaign portal placement, legendary equipment, and native save/reload verification remain outstanding.

### Legendary completion reward
The defeat ledger now supports an independently saved once-only legendary weapon claim (existing slot 0, trait 3, rarity 5, boss-scaled tier). The exit attempts collection after victory; the authored portal can call TryClaimDamnationLegendary again at the entrance or return approach if the bag was full. Failed saves roll back the item, instance ID allocation and claim flag. Old version-one victory records remain valid and eligible. This is a guaranteed existing legendary equipment code, not a uniquely named or modeled weapon; the dedicated weapon art and affixes still require authoring. No new key binding or auto-equip.

### Nine-part Ascendant questline
The existing quest journal and seven-slot tracker now expose one persistent chain with nine named objectives: Whispers Beyond Heaven, Three Broken Seals, Beyond the Mortal Gate, The Shattered Heavens, Infernal Descent, Abyssal Dominion, The Throne of Damnation, Return to the Mortal Realm, and Legacy of the Fallen God. Approaching and interacting with the configured entry reveals the Gate; defeating at least one existing dungeon boss in each of three different regions supplies the three seals. Successful travel and actual boss phase transitions advance the chain. Confirmed defeat, return travel, and legendary collection complete it. Quest milestone is additive save data; old victory saves migrate to the reward stage or completion. No new controls or new NPC actors. Actual campaign anchor placement, dialogue scenes, new quest-specific encounters, and native testing are still outstanding. The chain uses existing dungeon victories instead of inventing unimplemented physical seal items.

### Dom's Gate forecourt
Optional dedicated-realm geometry adds a 60 m by 50 m walkable forecourt with walls, six monumental columns, a gate arch, two raised side plinths and a named sign. Enable bEnableDamnationForecourt on a dedicated Dom arena with neither authored portal anchor assigned. Place the player start at local (0,-8300,120); the entrance is at (0,-6100,120), and return landing at (0,-8300,120). GetDamnationPortalPoints exposes the generated positions for existing Blueprint interactions. Authored anchors retain priority; a partial/invalid anchor configuration does not silently fall back. The forecourt uses the same three-region seal gate, nine-part questline, checked teleport, victory and reward rules; no new input bindings or automatic travel. The throne arena remains separate. This is primitive native geometry, not a fully populated kingdom or a packaged campaign level. Native QA must check root mobility, generated floor collision, capsule clearance, both portal directions, and authored placement. No changes to Dom's artwork or transformations.
