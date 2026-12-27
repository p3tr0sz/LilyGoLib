# Inventory: Stopwatch (`stopwatch`)

Read on 2026-12-26, `feat/app-platform` 9d3868c. Paths are below `examples/factory/`. Read `group-clock.md` first: this app
shares its service with Timer and Alarm. `WC` = `ui_watch_clock.cpp` as it was in commit 0cacce3 (1,279 lines, all three apps). Now the page is
`ui_watch_stopwatch.cpp`, on `services/clock/`; what the three share on the screen is in `ui_watch_clock_parts.*`.

## 1. Files

| What | Where |
|---|---|
| State, start, pause, reset | WC:46-52, :246-269 |
| Page | WC:152-161 (pointers), :570-688 |
| Text of a lap | WC:200-212 `format_hms()`, `format_stopwatch()` |
| Digits that do not jitter (shared with Timer) | WC:82-148 |
| Shared page parts: box, round button, icon | WC:528-568, :572-583 |
| Opening and closing (shared by the three) | WC:1241-1270 |
| Description | `shell/old_apps/clock_apps.cpp:18-27` |
| Copy of the description for the test | `shell/tests/app_table.h:89` |
| Pictures | `src/img_watch_icons.c`: `img_watch_lap`, `img_watch_reset`, launcher icon `img_watch_stopwatch`; made by `tools/gen_watch_icons.py:127-129` |

Nothing in `web_tool_*.cpp`. From `hal_interface.cpp` only `hw_haptic()` (:4880) and `hw_feedback()` (:4868).

## 2. What a person notices

- Only on boards with the watch UI, today only the Ultra (`services/board/hardware.h:109`) and its simulator. Left out with
  `EXCLUDE_CLOCK_TOOLS` (WC:21, `clock_apps.cpp:18`). Other boards have Clock Tools, which has no stopwatch
  (`ui_clock_tools.cpp:503-538`), although its summary says so (`clock_apps.cpp:59`).
- One page, title "Stopwatch", scrolls. From the top: time, two round buttons of 96 px with 48 px between, card with laps.
- Time: "MM:SS" in the 100 px font, from one hour on "H:MM:SS", from ten hours "HH:MM:SS" (WC:133-148). Beside it, grey and
  smaller, ".hh" hundredths (WC:663-673). Refreshed every 50 ms (WC:35, :687).
- Right button, accent colour: play when stopped, pause when running (WC:595). Vibrates START or STOP (WC:626).
- Left button, grey (WC:596-599, :630-644):

| State | Picture | Tap |
|---|---|---|
| Zero, never started | Lap flag, dimmed, disabled | Nothing |
| Running | Lap flag | Adds a lap, tap vibration |
| Paused | Reset arrow | Time and laps to zero, at once, no question; tap vibration |

- Laps: card hidden without laps. Rows "Lap 3" and the time of that lap alone, "00:12.34" or "1:00:12.34", newest first
  (WC:601-613). The running lap is not shown. At most 30 (WC:34); the 31st tap says "Lap list is full" as a toast and still
  vibrates (WC:634-642).
- Pausing does not add a lap. Resuming goes on from the same time and keeps the laps.
- Back: swipe right closes the app. No sub-pages, no texts of errors.
- **Goes on after closing** (WC:44-52): opened again, the time has gone on, with the laps. Nothing on the watch face or in
  the list tells that it runs.
- With the display off inside the app it goes on. On the face the watch goes into light sleep; the time goes on, because it
  comes from `millis()` (`src/display/LV_Helper_v9.cpp:189`), which counts sleep with the inner oscillator. See the
  question about accuracy in `group-clock.md`.
- **Nothing is saved.** A restart, power off or crash clears time and laps.

## 3. What it holds

- Static, always: `sw` 136 bytes (laps 30 × 4), `sw_ui` 68 bytes. No buffers, tasks, files or radios.
- While open: one LVGL timer, 50 ms (WC:687), also while stopped and while the display is off. Deleted with the page (WC:646-651).
- `clock_app_page` (WC:1243) shared by the three apps.
- Each tick writes 8 + 2 labels, one icon, one picture and two states, changed or not (WC:585-599).

## 4. Web and others

- No route, no event, no rule, no desktop app. `tools/web_api_test_memory.mjs:6` opens "Stopwatch" by name as its example of a leaking app;
  `tools/app_list_drag_test.mjs:11` relies on the order Stopwatch, Timer, Alarm in category Clock. `app_order_restart_test.mjs:74` has the id.
- A ring page (alarm, timer) opens on top; the stopwatch goes on below.

## 5. Description under the contract

`"stopwatch", "Stopwatch", "A stopwatch with lap times.", AppCategory::Clock, &img_watch_stopwatch`, frame `TitledPage`,
`is_available` never when `EXCLUDE_CLOCK_TOOLS` or not the watch UI, else nullptr; no resources, no buffers, needed memory 0
(not checked today). Past names stay: `core/app/app_past_names.cpp:32`.

## 6. Proposed split

| Part | Content |
|---|---|
| Service, built | `clock_service().stopwatch` of `services/clock/clock.h`: start, pause, reset, `lap()`, elapsed time and laps. Laps are times since the start, the first is index 0 |
| `domain/` | `lap_times`: split of a lap; `stopwatch_words`: "MM:SS", hundredths, lap text; which left button shows and whether it is enabled |
| `application/` | `StopwatchSession`: toggle, lap or reset, and what the page shows now, from the service's public header. `lap()` of the service gives the "full" result |
| `infrastructure/` | None, if stopwatch and vibration are services |
| `ui/` | One screen; digits and round buttons from `ui_kit` |
| `web/` | None |

`kept_until_restart` (in `unit/ble-scanner`) is no home for the state: it holds 64 bytes and the laps alone take 120.

Missing: `ui_kit`: digit cells, round button, tinted icon,
toast, the secondary text colour (the last comes with `unit/ble-scanner`), 100 px font. Full list in `group-clock.md`.

## 7. Tests and faults

Corner cases:
- Zero; toggle twice in the same millisecond; pause and resume adding up; reset while stopped and while running (the button cannot, the class must say what happens)
- Lap at 0 ms; two laps at the same time (split 00:00.00); lap 30, lap 31; lap after pause and resume; reset clears laps
- The wrap of the ticks, 30 laps and pausing are tested in the service. For the app: a time of more than 2^32 ms
- 59.99 s to 1:00.00; 59:59.99 to 1:00:00.00; 9:59:59 to 10:00:00; 99:59:59 to 100:00:00
- Closed and opened while running, paused, with laps; two openings in a row; opened when the engine never ran
- 30 rows built with little memory: the page must fail in `build()` or keep the laps, not half of them

Faults of today:
1. At 100 hours the digits start again at 00:00:00, because the tens of hours are cut to one digit and hidden (WC:139, :145). Laps show it right.
2. Gone with the service: after about 49.7 days of running the time wrapped to zero.
3. The 50 ms timer runs when nothing changes and when the display is off. Only power, nobody sees it.

Doubts, not to be changed in the rewrite: questions 5 and 6 in `group-clock.md`.

## 8. Screenshots

- `stopwatch-0.png` only: 00:00.00, dimmed flag, play, no laps. Equal in both baseline runs.
- Taken with the old program on 2026-12-26, in `~/Development/app-platform-build/baseline/screens-stopwatch/` with their steps: running, paused
  with one lap and the reset arrow, 30 laps, scrolled, "Lap list is full", after the reset. Still missing: 1:00:00 and more. The still
  simulator freezes `time()`, not LVGL's ticks (`tools/sim_still.c`), so a time is never the same twice: use them for the layout, by eye,
  and LVGL host tests on a fake clock for the numbers.
- Steps for sub-states go in `tools/app_screens/<app>.json` (`tools/app_screenshots.mjs:10`).
