# Shared character animation integration

Use the existing CharacterPresentationRig component on heroes, residents and enemies. Do not change original Z or Nyra meshes, materials, skeletons or authored combat sequences.

## Animation Blueprint inputs

- `GetRigMotionSample`: native CharacterMovement velocity for heroes; bounded, fresh measured displacement for offset-driven actors. Read `bValid`, `bMoving`, `LocalVelocity`, `GroundSpeed`, `bFalling`, `bSwimming`, `bCrouching`. Use motion validity and movement speed for locomotion transitions; a resident's state can outlive its short visual step because the world pulse is four seconds.
- `AnimationState`: Idle, Walk, Sprint, Swim, Airborne, Work, Social, Alert, Attack, Defeated. These are presentation inputs, not combat authority or montage commands. `GetAnimationStateSeconds` gives bounded time since the state transition.
- Existing authored attack, spell, dodge, hit, defeat and affection montages retain priority. Do not bind cosmetic root motion or gameplay notifies.
- Optional resident social cues use `Animation.Social.Concerned`, `Animation.Social.Hopeful`, `Animation.Social.Reassured`, `Animation.Social.Jealous`, `Animation.Social.Annoyed`, `Animation.Social.Tense`, `Animation.Social.Disappointed`, `Animation.Social.Pleased` and `Animation.Social.Comfortable`. Bind compatible non-root-motion montages in PresentationCues. Missing cues leave the current animation intact. Do not duplicate gameplay MontageCues.
- Existing Inn.*, Social.* and Dialogue.* cues continue unchanged. Kitchen familiars use their separate active-local procedural animation lifecycle.

## Social attention and expression authoring

- `GetSocialAttentionSample` exposes short-lived, validated head angles after verified social exchanges or focused dialogue. Use only when valid; blend back to neutral when invalid. Do not apply actor rotation.
- `GetResidentExpressionSample(Hero)` exposes semantic Face, Body and normalized Weight. Map existing authored expressions and additive poses by name (Smile, SoftSmile, Frown, Concern, Tension, Sadness; Open, Relaxed, Guarded, Withdrawn, Attentive, Alert). Unknown names and weight zero must blend to neutral. No automatic morph or bone writes are performed by C++.
- Emergency and hostile dialogue expressions override friendly reactions; transient ambient reactions fade over their last two seconds outside focused dialogue. Skip moving, defeated and minimal-tier residents. Keep gameplay, affection and staff montage ownership intact.
- These are game-thread read APIs; sample in the animation Blueprint's game-thread update and pass values to the graph. Do not call from worker-thread evaluation. Validate each authored rig independently, preserving the original heroes exactly.

## Native verification before release

In UE5 test both heroes with original assets, stationary and moving residents, every staff role, offset-driven enemies, elites, bosses and aquatic enemies. Verify walking versus blocked movement, sprint, swim, attacks, defeat, social cues and distance tiers; check no combat montage is interrupted. Verify teleports and reloads cannot produce false high-speed samples. Profile busy settlements and active kitchens on Windows. A source regression pass is not evidence that an animation asset is bound, that the graph is authored, or that native playback works. Missing character rigs and clips still require art production/import and review.
