# Fantasy body source variants

Three distinct, clothed, stylized-realistic adult fantasy silhouettes are derived from the standalone custom player pilot. These are source meshes, not finished photorealistic characters or cooked UE assets. They do not modify Z, Nyra, NPCs, existing saves, or any gameplay attributes.

| Source | Height | Proportions |
|---|---:|---|
| SK_MF_FantasyBody_Slender | 1.894 m | Tall, narrower torso and shoulders |
| SK_MF_FantasyBody_Broad | 1.840 m | Wider shoulders and chest |
| SK_MF_FantasyBody_Sturdy | 1.714 m | Shorter, broader hips and waist |

All preserve 1,888 vertices, 3,736 triangles, 18 named joints, skin weights, clothing vertex colors and four named regional physique targets. The height-dependent smooth warp also transforms joint centers, inverse bind translations, base normals and target position/normal deltas. Source pilot is unchanged. Each asset includes derivation metadata. All 81 combinations of four morphs at 0, 0.5 and 1 passed a source-space triangle area ratio check [0.5,2] and normal cosine > 0.5. This is not posed skinning or engine verification.

## Import procedure (PowerShell)

From the MoonfallUnreal directory:
```powershell
$env:MOONFALL_CUSTOM_BODY = "SK_MF_FantasyBody_Slender"
blender --background --factory-startup --python-exit-code 1 --python Tools/export_custom_player_physique.py
blender --background --factory-startup --python-exit-code 1 --python Tools/verify_custom_player_physique.py
```
Repeat with Broad and Sturdy. Existing outputs are intentionally never overwritten. Set the same environment variable before starting Unreal Editor, then run Content/Python/import_custom_player_physique.py in that editor. Each variant imports into a separate empty package namespace with source/FBX hash-bound roundtrip evidence. The original default pilot path remains unchanged when no variable is set.

Review posed geometry, animation retargeting, skin, clothing, materials, armor clipping, LODs and lighting. Each variant has different rest joint positions; use its own reviewed skeleton/retargeting setup. Do not bypass the existing runtime skeleton compatibility check or assign these assets to existing Z/Nyra characters. Selection UI, compatible animation graphs and armor for these models, final art polish, native compile, cooking and gameplay validation are not delivered by this change.
