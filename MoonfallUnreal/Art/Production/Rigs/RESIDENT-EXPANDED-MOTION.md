# Expanded resident motion source variants

Three independent glTF variants preserve the original Firstlight Civilian, Merchant and Questkeeper meshes, skin weights, skeleton, materials and original clips. They add 43 keyframed clips across the three variants (20, 22 and 22 total clips respectively). Existing original source files and hero assets are unchanged.

Each variant adds nine emotional clips, Wave and Bow. Civilian adds Cook, Clean, Serve and Study; Merchant adds InspectGoods, Negotiate and Restock; Questkeeper adds ExplainPlan, WarnDanger and CelebrateCompletion.

Import and review each variant independently in Blender, then export reviewed FBX skeletal mesh and baked actions for UE5.4. Do not overwrite existing UE packages or change Z/Nyra. Bind compatible, non-root-motion montage assets to the shared CharacterPresentationRig PresentationCues map, using Animation.Social.<clip> for the nine emotional cues and existing appropriate Inn.* or Dialogue.* cues for work and gestures. Validate posture, joint pivots, mesh deformation, blend transitions, foot placement and montage priority before assigning an NPC Blueprint. Clips are procedural prototypes with rigid weights; Unreal import, graph binding and native playback remain unverified.
