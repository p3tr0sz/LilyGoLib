# Handoff: Mesh app (2026-12-30)

**Merged into `dev` on 2026-12-31 (`5648a126`), at the word of the user, before the last checks had ended.** Of the next steps below, 1 and 2 are still
to be confirmed: the rest of the checks, and the last fix on the real watch, which goes there together with `feat/watch-ui-comfort`. 3 and 4 are done.
What follows is from the evening before.

The Mesh app makes the watch a Meshtastic node. Its code is finished and reviewed on branch `feat/mesh-app`, **pushed to GitHub, not merged**: the
full checks before the merge were broken off when the laptop had to go off. Only this file and the plan are on `dev`.

## What the user wants

- "merge to dev and push once the checks pass". No pull request.
- The user tests the battery with "Keep listening" on.
- Afterwards the plan, [next-step-mesh-phone-pairing.md](next-step-mesh-phone-pairing.md). Its six decisions are agreed.

## Where things are

| What | Where |
|---|---|
| Code | Branch `feat/mesh-app`, `c77ae85b` and a merge of these two documents. Worktree `.claude/worktrees/bridge-cse_01YN796e7ztuymt6ZJAbH1hP` in the main checkout, and `origin/feat/mesh-app` |
| What it does, protocol, limits, what to check on the watch | `docs/mesh-roadmap.md`, on the branch |
| Check setup | `~/Development/mesh-checks/`: `merge_checks.sh`, the libraries, a copy of the build project, and links to the worktree and to the baseline screenshots |
| Built firmware of `c77ae85b` for the T-Watch Ultra | `~/Development/mesh-checks/firmware/` (MD5 `37569eec…`). Not flashed: the watch runs the version before the last fixes, `v0.2.0+8c8792ef` |

## State of the checks on `c77ae85b`

Passed: `run_checks`, `fido2`, `sim_build`, `build_emulator_twatchs3`, `build_emulator_lora_pager`, `lvgl_events`, `api_simulator`,
`order_restart`, `hold_rows`, `last_screen`, `low_battery`, `steps_screen`, `steps_saved`, `face_corners`, `app_list_drag`, `lvgl_memory`. The
simulator tests of Mesh passed by themselves (`mesh_screen_test.mjs`, `mesh_background_test.mjs`), and `twatch_ultra` builds (flash 75.6 %).

Not finished: `app_leaks`, `missed_alarm_restart`, `alarm_file_and_notice`, the scenes of the apps, `dark_app`, `api_mock`, `ui_mock`, `ui_simulator`,
the screenshots, and the firmware of `twatch_ultra`, `twatchs3` and `tlora_pager` in this run. `twatchs3` was built before the last fixes, `tlora_pager`
not at all.

## Next steps

1. Run the rest. The simulator is built again, because the tests need it:

   ```
   SKIP="run_checks fido2 build_emulator_twatchs3 build_emulator_lora_pager lvgl_events api_simulator order_restart hold_rows last_screen low_battery steps_screen steps_saved face_corners app_list_drag lvgl_memory" \
     ~/Development/mesh-checks/merge_checks.sh mesh twatch_ultra twatchs3 tlora_pager
   ```

   Results are in `~/Development/mesh-checks/main/checks/mesh/summary.txt`. This copy of the setup has not been run yet. Do not change the worktree meanwhile.
   `compare_shots` ends with 1 also when all is well: look at the list. Expected are `monitor-3`, `sensor-0`, some of Settings, and what the new app
   Mesh moves in the list of apps. After a change of the code, run everything, without `SKIP`.
2. Flash the T-Watch Ultra with the firmware of that run, and see that it starts: `/api/caps` gives the first 8 digits of the MD5 as version.
   Before flashing, wake the watch. Then try again: a message with the app closed, and a touch while it sleeps with "Keep listening" on. The last fix
   changed how a touch wakes the watch (`sleepWithRadio()`), and that has no automatic test.
3. `git fetch origin dev`, then in the main checkout, where `dev` is checked out, `git merge --ff-only feat/mesh-app`. If `dev` has moved: merge it
   into the branch first and check again. Then `git push origin dev`, without force.
4. In `docs/mesh-roadmap.md` change the status from "branch `feat/mesh-app`" to merged, and let its stages 3 to 5 point to the plan.
5. Begin with step 1 of the plan, which also has the four weak spots of the code.

## Good to know

- The review of `4340290f` and `ce37049d` found nothing serious. Its 3 medium and 5 small findings are fixed in `c77ae85b`; that commit was not
  reviewed again.
- Meshtastic sources are GPLv3: values and formats only, no code and no `.proto`.
- A firmware build leaves `examples/factory/factory.ino.cpp` when it is broken off. Delete it before anything else is built or committed.
- No build with less than 2.5 GB of free disk; there were 7 GB.
- Other worktrees belong to other sessions.
