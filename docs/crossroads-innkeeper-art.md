# Pip Hearthfoot — dedicated innkeeper character

Art target: an adult, cute, full-figured female fantasy innkeeper with a generous bust, soft waist, broad hips, realistic anatomy and a warm, expressive face. Keep her existing Hearthfoot ancestry, name, faction and protected service role. Auburn hair, freckles, a fitted medieval tavern dress and practical apron are proposed creative defaults.

## Authoring and integration
- Create a dedicated Blueprint derived from AMoonfallWorldNPC. Assign a newly authored skeletal mesh, animation blueprint and physics assets; do not reuse or alter Z, Nyra or any original character art.
- Build the full figure into the authored mesh and fit the garment to that mesh. Use physically plausible deformation, skinning, hair and cloth, not exaggerated global bone scaling. Maintain the native root collision and use non-colliding presentation components.
- Assign the new Blueprint to the arena's CrossroadsInnkeeperClass field in an authored level. Hide only the placeholder Body's rendering (not its collision) after verifying the skeletal presentation. Do not override the resident identity in construction scripts.
- Use the existing character rig for a friendly smile, greeting gestures and optional serving animations. Preserve the stable resident ID, ancestry, faction, routines and protection.
- Verify different camera angles, seated and standing poses, serving reach, clothing intersections, animation transitions, interaction range, performance and absence of changes to other residents.

The native spawn path supports an authored class and retains the default NPC when none is set. This change does not contain a finished skeletal mesh, texture, rig, garment, physics asset or Blueprint; stock maps will still show the existing placeholder until an authored class is assigned. Unreal compilation and in-game visual verification are pending.
