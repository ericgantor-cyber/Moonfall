# Guard combat presentation bindings

These are optional cosmetic hooks for the native guard warning and resolved strike. They do not control damage, movement or evidence.

| Cue | Authoring requirement |
| --- | --- |
| Guard.WarnHalt | Non-looping halt/warning gesture, in-place. The Firstlight City Guard source WarnHalt clip from the separate production-art branch is a candidate. |
| Guard.Strike | Non-looping in-place sword strike montage compatible with the imported guard skeleton. Author and review a guard-specific strike before enabling. |

In an authored guard Blueprint, import and review compatible skeletal meshes and animations, create montages, configure their slots in the Animation Blueprint, and assign the two keys in the existing CharacterPresentationRig PresentationCues map. No automatic asset loading or hero art replacement. Use root-motion-free montages and preserve other animation groups. Reduced Motion and minimal visual tier suppress new cues.

Native authority commits the warning first and applies damage through the existing combat pipeline before the strike cue. The strike montage is impact presentation, not the authority for hit timing. Existing HUD countdown remains the fallback. Source cue plumbing is not a cooked animation asset or a verified editor binding. Verify montage playback, transitions, clipping and actual hit synchronization in Unreal before release.
