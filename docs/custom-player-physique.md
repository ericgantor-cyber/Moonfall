# Custom player physique (first implementation)
This is a cosmetic, persistent progression system, not a stat multiplier. Original Z/Nyra assets and NPCs must not receive either opt-in tag.
* The custom player pawn must carry actor tag `Moonfall.CustomPlayer`; its skeletal body mesh must carry component tag `Moonfall.CustomPlayerBody`.
* Author two compatible morph targets on that custom mesh: `MF_PlayerMuscle` (muscular definition) and `MF_PlayerConditioning` (athletic conditioning). No original art or skeleton scaling is performed. Call RefreshPlayerPhysique after custom mesh assignment/possession.
* Successful sword hits and actual grounded sprinting advance cosmetic values. Completed authored workout interactions can call CompletePlayerWorkout(true/false) after completion; a ten-second cooldown limits repeated awards. Workout props, animation, nutrition, armor morphs and character-panel preview are not included in this pass.
* The existing world-save transaction stores two bounded tagged values. Older saves default to neutral. Existing stats, collision, hitboxes and equipment are unchanged.
* Before shipping: author and verify morph targets, implement workout interactions, test compatible armor at all blends, verify saved appearance after possession and reload, confirm Z/Nyra and NPCs remain visually unchanged, run native automation and packaged GPU tests.
