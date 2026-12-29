# Milestone 5: what holds for every unit

Started by the user on 2026-12-28. Base: feat/app-platform at c6ad750. Milestone 5 = waves 2 and 3 of `docs/app-platform/briefs/contract-review.md`, section 7: Timer, Alarm, SD Card; then Display Test, Help, Power.
Beside it a small Steps app, asked for by the user on the same day.

- Read first: `docs/app-platform/agent-rules.md`; in `docs/next-step-sd-apps-and-memory.md` "Must-have: structure and code rules", "The app contract", "Automated unit tests" and "After the display timeout an app
  is dark, not asleep"; then the inventory of your app in `docs/app-platform/briefs/`, `HOW.md` there and, where named, the group file. The finished apps `apps/stopwatch/`, `apps/vibration/` and `apps/motion-sensor/` are the model.
  Paths and names in the inventories are from 2026-12-26: `ui_kit/` has the real cards, pages, wheels, pills and toasts now, `wiring/` connects what the start needs.
- The app keeps its id, name, place in the list and what a person notices. A fault listed in the inventory is repaired only if the unit brief says so; others are reported.
- The old file and its description go when the new app is in; nothing of it stays unused.
- Everything made for a screen is made inside `ui_try_build()`; nothing is drawn in the dark, and with the light the page is up to date at once; closing in every state and with every sub-page open leaves nothing behind.
- Tests: domain and application as host tests, the screen with real LVGL, one scene in the simulator tests. About ten faults planted by you, each noticed.
- "Before" pictures of the states the inventory names as missing are taken from the old app BEFORE you change it, with the clock standing still, and compared with the new one. Differences are named one by one.
- At the end: run_checks with the base in checks_base.txt, LVGL on 9.5.0 and 9.6.0, three simulators, app_leaks, dark_app, pictures, one firmware (twatch_ultra; the size before is in the status file).
- Lists that several units change (`apps/app_list.cpp`, `shell/old_apps/*.cpp`, the exceptions, the coverage map): only your own lines. The coordinator merges one unit after the other.

## Traps found during milestone 5
- `echo "$(date) ... rc=$?"` always says 0: `$?` is the result of `date` there. Keep it first: `"$@" > log 2>&1; rc=$?`. A summary counts only together with the last lines of the logs.
- One build at a time in a work folder: a firmware build and a simulator build of the same folder take `factory.ino.cpp` away from each other, or compile the other's. `build.sh` queues each kind only for itself.
- While the Mac's lid is closed it is awake for seconds only: no run with a time limit, no simulator scene, no `run_checks`.
