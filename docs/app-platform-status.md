# App platform: status

The plan is [`next-step-sd-apps-and-memory.md`](next-step-sd-apps-and-memory.md). This file says where the work is,
so another session can take over. Scope of the current work: steps 1 to 3.

Branches: `feat/app-platform` in LilyGoLib and in LilyGoLib-PlatformIO. Both are needed: the second one sets C++17.
Neither is pushed.

## Progress

| Step | Unit | State |
|---|---|---|
| 1 | C++17 on the watch | Done, builds. Not run on a watch |
| 1 | Structure check, `tools/check_architecture.py` | Done, 337 exceptions |
| 1 | "Before" screenshots | Done, see below |
| 1 | Memory tracking | In progress, `unit/memory` |
| 2 | App contract: interfaces in `core/app/` | Done |
| 2 | Registry, shell, adapter, ids | In progress, `unit/contract` |
| 2 | Declared buffers, need, exclusive mode | Open |
| 3 | Rewrite app by app | Open |

## Sizes

Bytes, as PlatformIO reports them at the end of a build.

| After | Watch flash | Watch static RAM | Pager flash | Pager static RAM |
|---|---:|---:|---:|---:|
| Start, e352bcd | 4,442,193 | 113,808 | 3,072,193 | 95,356 |
| C++17 | 4,439,037 | 113,808 | 3,071,481 | 95,356 |

## Contract changes

- `create()` takes an `AppContext`, so declared buffers reach the app without static variables.
- `AppFrame` says whether the shell draws the title bar and page, or the app fills the screen.
- `icon` is an untyped LVGL image source, because `core/` does not know LVGL.
- The registry asks `is_available()` before it checks that a description is complete, so an app left out of the build keeps its line in `app_list.cpp` and needs no `create()`.

## Open checks

On the watch:

- C++17 build starts and runs.

With a real card: none yet.

## Known problems found on the way

- Mic: when the microphone does not start, its error screen has no way back. Always so in the simulator. To fix
  in the rewrite of Mic.

## How to build and check

- `~/Development/app-platform-build/` holds one folder per unit of work, each with a source worktree and its own
  copy of the build project. `new_unit.sh`, `build.sh` and `drop_unit.sh` there create, build and remove them.
  `main/` is the integration build of `feat/app-platform`. `baseline/` has the simulator program and screenshots from
  before the work.
- `tools/run_checks.sh` runs the structure check and the host tests.
- `tools/run_still_sim.sh <program> <port>` starts a simulator with a fixed clock and fixed sensor values;
  `tools/app_screenshots.mjs` takes and compares the screenshots.
- Simulator build does not have: Accel, BLE HID, Compass, GNSS, INA219, IR, Keyboard, LoRaWAN, NRF24, Net Radio,
  Player, Recorder, Sub-G, Thermal, Track Log. Their screens cannot be compared.
