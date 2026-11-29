# Roster presentation: environmental integration

The shared actor rig accepts explicit authored material scalar bindings. It never changes the source artwork or gameplay stats.

| Actor | Control ID | Values | Update source |
| --- | --- | --- | --- |
| Hero | `WaterImmersion` | 0 dry-state, 0.5 swimming, 1 submerged | Swim-state transition, respawn and bounded retry |
| Resident | `WeatherWetness` | 0 other weather, 0.6 rain, 1 storm | Existing bounded living-world pulse, except Minimal tier |

These are material inputs, not a drying simulation or an outdoor-exposure test. The material author must decide how they affect the visual surface. The controls are absent by default and only existing normalized scalar parameters on explicitly bound slots are supported. No new texture, mesh or material assets are included. The hero retries the immersion material at most four times per second between transitions when an explicit binding exists; transitions and respawn request immediate refresh. Dedicated servers skip this visual work. The resident pulse updates again when the tier becomes eligible.

## Runtime acceptance
- Test swimming entry, submersion, resurfacing, exit, death and respawn with an authored parameter.
- Test rain, storm and clear transitions on an authored resident; verify full/reduced detail resumes updates after minimal detail.
- Confirm the shared source material and another actor's material are unchanged.
- Confirm missing parameters and static placeholder meshes remain safe, and gameplay movement, breathing and save behavior remain unchanged.
- Native UE5 compile, runtime acceptance and visual inspection remain required.

## Equipment appearance
In an authored hero Blueprint, attach each optional armor/weapon/accessory static mesh to an existing skeletal socket and disable collision, overlaps and physics. Call `RegisterEquipmentVisual(Visual, Slot, ItemCode)` after component registration. Multiple components can represent the same exact item code. Only registered leaf components on the hero mesh are controlled; default artwork remains untouched. Up to 64 components are accepted. The existing hero Tick refreshes registered pieces at most four times per second, using the validated owned loadout outside save/load/craft transactions. No separate ticking component is introduced. This is exact-item visibility, not procedural armor generation or skeletal clothing deformation. Test equip/unequip, replacement, ring duplicates, crafting, failed transactions, save/load and mesh replacement with authored content. Native runtime testing remains required.

## Consolidated safety and lifecycle
- All rig reads and mutations validate the registered mesh, owner, preferred rig and observed asset through a shared path. Pure queries fail closed without discovering a replacement. Mutating calls can refresh a stale rig.
- Explicitly call `RefreshRig` after adding or replacing a skeletal mesh, particularly on an NPC that previously had no skeletal asset. No per-actor polling was added.
- Material ownership tracking is discarded when the active rig component changes; duplicate material aliases are rejected. No-op scalar requests avoid material allocations or render updates.
- `UnregisterEquipmentVisual` releases a wardrobe component and restores its original visibility if it is still safe to manage. Class-default objects cannot register visual pieces. A component that is reparented or repurposed is deliberately not mutated.
- The source CI suite now checks the common rig validation, targeted animation stop, all three actor integrations, cosmetic montage isolation, material ownership and wardrobe transaction guards. These checks are not a substitute for native positive-path tests with authored skeletal content.

### Automatic material cleanup
Before an authored in-place skeletal asset swap, call `PrepareRigForAssetChange()` and proceed only if it succeeds. It restores original materials of still-owned slots and discards stale tracking for externally replaced or removed slots without modifying them. A failure may follow partial successful cleanup, so resolve failed still-owned slots before swapping. On rig component changes or EndPlay, the adapter restores still-owned material slots on the previous registered mesh when the recorded skeletal asset and owner remain unchanged. If the asset was already swapped in place, it clears an exact lingering owned dynamic override (without installing an old material), allowing the new asset to provide its default. Externally replaced slots, invalid slots and destroying actors are left alone. Native positive-path validation is still required.

### Authored armor coverage
Use `RegisterLayeredEquipmentVisual(Visual, Slot, ItemCode, CoverageGroup, LayerPriority)` for overlapping pieces. Priorities are 0–255. A named coverage group shows only equipped, valid pieces at its highest priority; equal priority pieces coexist, and unrelated groups are independent. `NAME_None` with priority zero retains the original behavior. Example: a torso underlayer at priority 10 is hidden by a worn breastplate at priority 20, then returns when the breastplate is unequipped. This controls visibility only, not collision, stats, mesh deformation or automatic clipping detection. Validate with authored equipment assets in native UE5.

### Character-specific fitting
Registration records the exact body skeletal asset, equipment static asset and attachment socket. A still-owned piece with the same asset/socket is hidden when the body changes, even if the replacement lacks that socket; it cannot suppress other fitted armor. Restoring the original body restores eligibility. For a different body with an unchanged armor asset and socket, call `RefitEquipmentVisual` only after authoring verifies the fit; it retains the original visibility and equipment identity. A changed armor asset or socket requires explicit unregister/re-register. Components repurposed by external code (different attachment, geometry or socket) are left alone; unregister does not restore stale visibility. This is a fit-identity safeguard, not automatic geometry fitting or clipping correction. Native positive-path testing remains necessary.

### Equipment appearance progression
`RegisterProgressionEquipmentVisual` accepts two valid item codes defining an inclusive tier range within one canonical item slot, trait and rarity. Only currently equipped, validated items within that range can display the authored piece. Exact-code registration remains compatible. Author non-overlapping ranges for mutually exclusive variants, or use a shared coverage group and priority to select an outer appearance. Rarity ascension requires a separately authored range. No new meshes, crafting rules, stats or saved equipment fields are introduced. Native runtime verification is required.

### Optional appearance customization
`SetEquipmentAppearanceEnabled` toggles a registered, currently fitted cosmetic piece. Disabling hides it immediately and excludes it from coverage selection so eligible lower layers can return. When local access and committed-loadout guards permit, either change immediately re-evaluates wardrobe coverage, including in paused menus; otherwise the bounded refresh retries. Enabling never displays an unequipped item. This preference is runtime-only and defaults to enabled for new registrations; it is not a saved player customization setting. Native testing and authored components remain required.

### Equipment interface binding
`GetEquipmentSlotAppearanceState(Slot)` reports Unavailable, Enabled, Disabled or Mixed for the currently worn, validated item and its fitted registered pieces. `SetEquipmentSlotAppearanceEnabled(Slot, Enabled)` updates those pieces together and refreshes all coverage groups immediately, including while the equipment menu is paused. Local control and committed equipment state are required. The existing Stats & Gear page shows optional head/back buttons on panels at least 360 pixels wide and exposes LB/RB shortcuts for supported slots. Gear cards report the preference state when space permits. Mixed means some fitted pieces are enabled; toggling mixed enables all matching pieces. Preferences belong to individual registered pieces, not every future item in a slot, and are not persisted. Native positive-path and controller verification remain required.

### Rig selection safety

An explicit valid same-owner PreferredRigMesh always takes precedence. Without one, ACharacter uses only its canonical body mesh; non-Character actors auto-select only when exactly one valid skeletal mesh exists. Multi-mesh NPCs, enemies and bosses must explicitly select their authored body rather than risk animating hair, armor or accessories. No assets are changed.

### Resident environmental gestures

Optional presentation cue IDs `Environment.Alarmed`, `Environment.Vigilant`, and `Environment.Storm` are requested on eligible state transitions using the existing living-world pulse. Danger takes precedence over weather; conversation, downed or held companions, minimal-tier actors and dedicated servers suppress requests. Leaving those conditions permits a new reaction on re-entry. Missing or blocked cues are not retried every pulse. Author cosmetic-only, non-root-motion montages for the existing rig; no assets, AI decisions or movement rules are changed. Native verification remains required.

### Boss phase material presentation

Optional authored scalar `Combat.BossPhase` receives 0, 0.5 or 1 for phases 1, 2 and 3. The existing AI update synchronizes valid boss rigs and retries after asset swaps. Missing bindings and minimal-tier or dedicated-server actors skip the update. The material adapter retains per-instance ownership and suppresses unchanged writes. No combat animation, collision, damage, warning, phase timing or base artwork is changed. Author an appropriate material parameter before use; native visual verification remains required.

### Enemy damage-wear materials

Optional scalar `Combat.DamageWear` maps current health relative to validated spawn maximum into 0–1 wear, in 0.1 increments. It is available to ordinary enemies, elites and bosses with authored material bindings, skips minimal-tier rigs and dedicated servers, and does not modify health, attacks or collision. Defeated actors retain the existing defeat path. Author material effects such as scuffs or cracked armor; this change does not create or alter art assets. Native visual verification is required.

### Expanded roster material reactions

The existing hero presentation refresh (0.25 seconds) now supports independently authored `Combat.DamageWear` and `Combat.Fatigue` controls based on validated health and stamina, quantized in 0.1 steps. No bindings means no work beyond the binding checks. Enemies expose `Combat.PosturePressure` and `Combat.PostureBroken` via the existing AI update; residents expose `Environment.Alert` and `Environment.SeekingShelter` via the existing living routine. These are opt-in cosmetic signals, not new gameplay rules or physical evidence of shelter. Dedicated servers skip visual work; distant NPCs and enemies retain their minimal-tier budget. No original art, textures or models have been edited. Native material authoring and visual testing remain required.

### Continuous enemy material budget

Damage wear and posture pressure are sampled at most every 0.25 seconds during a stable visual tier, with immediate resampling on tier changes. Boss phase and broken-posture flags are still evaluated on each existing AI update. No new Tick, timer or combat timing changes; native profiling remains required.
