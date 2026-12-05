# World animation coverage

The goal is animated presentation throughout the game, not just inn cooks. This branch adds six independent motion variants with 51 additional clips. Together with the three expanded resident variants and the original sheep-chef model, the ten source variants contain 181 clips (including retained clips). Two additional original creature models add 31 clips, bringing the tracked source total to 212 across twelve variants. Original models and Z/Nyra artwork remain unchanged.

| Family | Source coverage | Remaining work |
| --- | --- | --- |
| Citizens, merchants, questkeepers | 64 clips across three variants | Import, graph and montage assignment, playback |
| City guard | 22 clips | Import and guard-specific assignment |
| Warden, Ashen boss, Frostbound | 56 clips across three variants | Import, skeleton-compatible assignment, combat timing review |
| Moonfang | 16 clips | Creature graph, locomotion and feeding review |
| Veilwing | 13 clips | Flight and landing graph review |
| Sheep chef | 10 clips | Replace procedural fallback only after reviewed import |
| Eclipse dragon | 18 clips, 20 joints | Import, flight and ground graph, feeding and rest review |
| Abyssal hunter | 13 clips, 10 joints | Import, aquatic graph, collision-independent swimming and combat review |
| Divine motion preview | 27 clips, 14 new | Retarget to original god rigs, verify signature and transformation timing; preview armor is not god artwork |
| Z and Nyra | Existing original assets; shared graph inputs only | Review existing bindings without replacing art |
| Other gods, dragons, aquatic enemies, wildlife, inn staff, specialized NPCs | Shared framework or existing routines; no comprehensive unique source-asset coverage established | Inventory, author missing rig/clip sets, import and bind per family |
| Doors, boats, spells, equipment and environmental objects | Outside this character-rig source pass | Separate object/FX animation audit |

Use the reviewed Blender-to-FBX workflow and separate /Game/MoonfallProduction/Rigs/<Variant> folders. Run Content/Python/audit_world_animation_coverage.py in UE5 to report imported skeletal mesh and sequence compatibility; it never writes assets. Native graph binding, gameplay animation priority, actual character assignments and packaged Windows playback must still be verified. These keyframed clips are procedural motion prototypes, not proof of finished animations or runtime coverage. Combat pose names do not add gameplay abilities or change balance.
