# Deep Waters preview

This is an isolated UE5.4 greybox, not a campaign map or a finished art pass.
The six rooms have open roofs and separate air pockets. No campaign save changes,
loot grants, new character art, or ferry route changes are required.

## Install in Unreal Editor

1. Compile MoonfallUnreal (including the MoonfallAirPocket class).
2. Create a dedicated empty map at /Game/DeepWaters/Maps/DeepWatersPreview.
3. Set World Settings > GameMode Override to MoonfallNorthPreviewGameMode.
4. Author a rectangular, axis-aligned PhysicsVolume with Water Volume enabled.
   Minimum dimensions: 6000 x 4000 x 500 cm. Select this volume.
5. Remove any existing PlayerStart in this dedicated map.
6. Execute Tools/install_deep_waters_preview.py inside Unreal Editor.
7. Inspect generated geometry and save the preview map manually.

The installer refuses other maps, incompatible game modes, undersized volumes,
and duplicate installation. On placement failure it attempts to remove only
actors created in that invocation.

## Acceptance checks (native editor required; not yet executed)

- Enter the pool from the dry dock; verify native swimming mode and surface speed.
- Tap Space/A to ascend and Q/B to dive; tap again to stop vertical intent.
- Visit all six rooms without a collision trap; escape directly upward.
- Test each air pocket with the hero's eye inside and outside its bounds.
- Verify three-minute standard breath and six-minute Shadowborn breath.
- Verify drowning pulses and stop drowning when reaching air.
- Verify the dry dock can be reached from the water.
- Verify existing menus, land controls, and ferry behavior are unchanged.
- Verify campaign save slots remain untouched during preview play and respawn.

The preview includes six session-only treasure chests, one per grotto. Collect them using existing pickup controls or auto-loot while swimming within reach and line of sight. The contextual HUD counts unique discoveries out of six. Claims survive hero respawn but reset when the preview world ends. No gear, XP, or currency is granted.

Acceptance checks: collect each chest once; verify duplicate IDs cannot increase the count, blocked sight prevents collection, and campaign inventory remains unchanged.

Six preview aquatic guardians use three-dimensional swept pursuit within a bounded home territory. They have six distinct profiles, windups of 0.75–1.4 seconds, named attacks and a contextual countdown, check line of sight and range before attacking, cancel attacks when the swimmer enters an air pocket or leaves the territory, and return home. Existing damage and parry rules apply; defeating them grants no campaign XP or equipment.

Native acceptance checks: verify each guardian can be hit while swimming, a wall blocks its bite, air pockets cancel its warning, and land enemies remain unchanged. Verify enemy placement and warning readability in the editor.

Final water materials and campaign placement are pending. Existing campaign equipment transactions remain unchanged.

## Encounter overhaul

Saltveil Hunter, Pearlback, Lantern Eel, Kelp Stalker, Glassfin Rare, and Brineheart Leviathan use different health, damage, reach, movement speed, recovery and silhouettes. The Leviathan has faster recovery at 65% and 30% health. The HUD reads the same live warning as the attack resolver. Underwater melee can aim vertically with camera pitch; diving uses the authored pool geometry rather than a fixed 3.3 m depth limit. These are preview encounters, not production bosses. Each ordinary grotto has a 70% chance of its original creature, with 30% distributed across the other three ordinary profiles. Glassfin has a 25% chance in its own grotto; otherwise a common creature appears. The final Leviathan is guaranteed. Rolls happen once per creature at world start, not each tick or hero respawn, with no additional actors. Preview creatures fail closed outside the preview game mode. Native checks must confirm that low breath remains visible over menus and the small-window HUD does not clip.

## Underwater presentation

Run `Tools/create_deep_waters_material.py` in the UE5.4 editor before installing the preview. It creates a new, two-sided translucent unlit material under `/Game/DeepWaters/Materials` without overwriting an existing asset. The installer requires this material and uses a noncolliding plane aligned with the water volume. Existing installed previews must be rebuilt in a clean preview map to include the plane; the duplicate guard remains in place.

Camera-local depth enables a subdued tint and six small rising ambient cues, with no ambient movement in Reduce Motion mode. The hero exposes `WaterStrokeSpeed`, `WaterVerticalSpeed` and `OnSwimmingStateChanged` for authored animation graphs; no original hero mesh, texture, or montage was changed. The shader is a simple translucent preview surface, not a physically simulated ocean. Native checks: inspect the surface from above and below, verify spell traces and ascent are unobstructed, confirm the camera rather than the hero eye controls the tint, and verify Reduce Motion removes moving cues. Actual swim animation assets still require authoring and binding.

## Shipwreck exploration and ferry swimming

The isolated pool now has two open-roof wrecks: Blackwake Wreck and Moonspine Wreck. Swimming through their interiors records one discovery each for this world session; the HUD shows both wrecks separately from the six grotto claims. The wrecks use collision-backed greybox hull fragments and leave a clear route upward. They do not grant campaign loot.

The existing Northern Expanse ferry cancels its voyage when a living passenger enters native swimming mode. Cancellation restores the voyage camera and resets the vessel without relocating that swimmer or recording a successful landing. Dry-land abort recovery remains unchanged. This does not yet create an ocean corridor or connect the two preview maps; ferry water volumes and actual shoreline approaches must be authored and tested in the editor.

Native acceptance: enter each wreck from its open end, ascend freely, confirm each discovery counts once, and leave a ferry into an authored water volume. Confirm the passenger is not teleported, no arrival reward is recorded, and normal dry-harbor abort recovery still works.

## Manual diving and current channels

There is no emergency shoreline teleport or rescue input. Ascend manually with Space/A, dive with Q/B, or use a real air pocket. Oxygen, drowning and normal checkpoint respawn remain unchanged. D-pad Up remains NPC/menu navigation. The preview's opposing current channels retain their 0.18 peak input but fade smoothly at their depth and lateral boundaries; no current pulls the hero vertically or acts during ascent or inside an air pocket. The contextual HUD explains how to steer across active flow.

Native acceptance: cross both current lanes at several depths, ascend through each boundary, confirm F1 and D-pad Up do not move the swimmer, verify air-pocket refills and normal drowning/respawn, and confirm keyboard/controller NPC and menu controls still work. No production map or original character art changes.
