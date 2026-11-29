# Quest progression and journal QA

This guide describes the current UE5 source contracts, not a verified native build. It supersedes the older three-row tracker and middle-mouse pagination design from this branch.

## Current quest rules

- The named journal catalog contains 27 resident contracts, including the two Firstlight residents and twelve regional waystation residents. The journal also supports twelve automatic regional objectives, two per region.
- Accept up to 100 resident contracts; retain at most 256 resident quest-state records. The capacity is not a claim that 100 distinct contracts are currently authored.
- Track at most seven objectives at once, independently of the accepted-contract capacity. Automatic tracking prioritizes turn-in-ready contracts and fills remaining slots with regional objectives. Manual tracking is intersected with the active mask; an eighth selection must not change the previous selection or disable automatic tracking.
- Resident state 1 means accepted and state 2 means completed. Quest identity is the stable resident ID, not its displayed name. Regional objectives use existing discovery and boss progress, not a second contract reward.
- The quest log opens with L, using the Atlas panel. J opens the Atlas. The quest log supports selection, page navigation, individual tracking, AUTO TRACK and return to the map. Test current pointer and controller routing rather than assuming legacy bindings.

## XP policy

For a validated resident salvage cost from 1 through 30 and player level from 1 through 99, the portable reward is min(300, 20 + 2 * cost + 2 * level). At level 100 the reward is zero. Examples: cost 10 at level 1 gives 42 XP; cost 20 at level 50 gives 160 XP; cost 30 at level 99 gives 278 XP. Contract ranks are APPRENTICE (1–10), ADVENTURER (11–15), VETERAN (16–20), and MASTER (21–30).

The preview uses the shared PreviewGain policy, caps the intermediate XP at 1,000,000 without overflowing addition, and mirrors the level threshold 100 + 55 * (level - 1). Compare preview with the actual turn-in result, including a level-up and a level-100 transition. Do not grant XP from a preview.

## Source verification

Use the existing quest XP, quest journal and world quest policy/source regression suites. Keep the current shared journal paging and active-mask rules; do not restore the removed legacy MoonfallQuestLayout geometry helper.

## Native Windows QA still required

1. Accept several contracts, then track and untrack them through the quest log. Verify the seven-objective limit, auto reset, and active-mask cleanup on completion.
2. Check the journal on small and large windows, including pagination, resize, pointer hit regions, controller selection and returning to the Atlas. Confirm every active objective is reachable.
3. Turn in a ready contract; compare XP, level, salvage, bond and reputation before and after. Repeat the interaction and reload to detect duplicate rewards.
4. Exercise a deliberately failed save in a disposable profile. Verify rollback of the complete reward transaction, then retry successfully.
5. Visit Firstlight and the six waystations; confirm resident identity, discovery and boss objective progress, and stable save/load behavior.
6. Compile UE5.4 natively and verify Windows gameplay and packaged UI. Record real test results separately from portable/source CI.

No production behavior or original character artwork is modified by this guide.
