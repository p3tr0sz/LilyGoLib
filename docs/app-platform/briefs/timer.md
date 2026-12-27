# Inventory: Timer (`timer`)

Read on 2026-12-26, `feat/app-platform` 9d3868c. Paths are below `examples/factory/`. Read `group-clock.md` first: engine and ring page
are described there. `WC` = `ui_watch_clock.cpp` as it was in commit 0cacce3. Now the page is `ui_watch_timer.cpp`, on `services/clock/`;
what it shares with the other two on the screen is in `ui_watch_clock_parts.*`.

## 1. Files

| What | Where |
|---|---|
| State, start, pause, time left | WC:54-61, :271-297 |
| End of the timer, ring page | WC:488-495, :366-482 (shared with Alarm) |
| Page | WC:163-173 (pointers), :690-931 |
| Custom page (wheels) | WC:825-869, options :188-196 |
| Digits, box, round button (shared) | WC:82-148, :528-568 |
| Recent lengths, saved | `hal_interface.cpp:2598-2625`, in the settings struct :57, JSON :607-615 and :674-682; `hal_interface.h:1412-1415`, :1423-1424 |
| Wheels and pills (shared UI) | `ui_watch_pages.cpp:317` action, :1091 wheel, :1114 wheel page, :1132 numbers, :1194 icon action, :1402 toast |
| Description | `shell/old_apps/clock_apps.cpp:29-38`, `shell/tests/app_table.h:92` |

## 2. What a person notices

- Only with the watch UI, like Stopwatch. Title "Timer". Two views on one page.
- **Idle:** three round buttons to a row, up to 112 px: "1 min", "3", "5", "10", "15", "30 min", number over unit (WC:692, :882-892).
  Under them, only if there are any, the caption "Recent" and up to 3 round buttons (WC:747-768). Then the pill "Custom".
- Text of a recent button (WC:716-735): "45\ns", "1 h\n30 min", "5 min\n2 s", with all three units "1:05:10".
- A tap on a preset or a recent one starts at once. Vibrates START.
- **Custom** opens a sub-page "Custom timer" with wheels for hours, minutes, seconds (0-23, 0-59, 0-59, endless) and a pill with a
  play sign (WC:855-869). The wheels start at the newest recent length, else 0:05:00. All zero: toast "Pick a time first",
  the page stays. Start closes the sub-page and shows the running view. Swipe right goes back without starting.
- **Recents** (WC:702-707, `hal_interface.cpp:2606-2625`): newest first, 3 at most, no doubles; an equal one moves up. A length that
  equals a preset is not kept, a preset start changes nothing. A recent started again moves to the front. Saved in `settings.json` as
  `timer_recent` (seconds), on internal flash and the card. They cannot be deleted one by one.
- **Running or paused:** ring of 220 px that empties, in it the time left "MM:SS" or "H:MM:SS", rounded up to whole seconds
  (WC:788-792); buttons of 88 px: cancel (cross, grey) and pause or play (accent). Refresh 200 ms.
  Pause and cancel vibrate STOP, resume START. Cancel asks nothing.
- One timer only. While it runs there is no way to the presets but to cancel.
- **At the end** (WC:491-495): the page, if open, goes back to idle and to its top. The ring page opens over everything:
  bell, "Timer done", the length it was started with in large digits, "Stop". No snooze or repeat. Vibrates ALERT every 1.2 s, keeps the
  display on, and goes away by itself after 60 s without a trace (WC:29-30, :399-408).
- **Goes on after closing**, also with the display off. In light sleep the watch wakes at the end (WC:347-352,
  `ui_watch_shell.cpp:354`); from deep sleep or power off it does not. A restart loses the timer; nobody is told.
- Settings > Vibration off silences the button vibrations, not the ring (`hal_interface.cpp:4885-4887`); Settings says so (`ui_sys.cpp:1101`).

## 3. What it holds

- Static, always: `tmr` 16, `tmr_ui` 68, `custom_wheel` 12 bytes; `hour_options` 72 and `minute_options` 180 bytes, shared with Alarm.
  Saved lengths: 9 bytes in the settings.
- While open: LVGL timer 200 ms (WC:930), also in idle and with the display off. No tasks, buffers, files or radios.
- Starting an unlisted length writes `settings.json` twice (flash and card) on the UI thread.

## 4. Web and others

- No route, event or rule. The settings file can be read and written over the files API; a wrong length above 23:59:59 reads as empty (`hal_interface.cpp:2603`).
- `watch_clock_next_wake_ms()` is used by the shell. `tools/web_api_test_memory.mjs` opens "Timer" by name.

## 5. Description under the contract

`"timer", "Timer", "A countdown timer with an alert when it ends.", AppCategory::Clock, &img_watch_timer`, `TitledPage`, availability as
Stopwatch, no resources, no buffers, needed memory 0.

## 6. Proposed split

| Part | Content |
|---|---|
| Service, built | `clock_service().countdown` of `services/clock/clock.h`: the countdown, its state, time left and length, and the recent lengths. The end, the wake-up and the ringing are not the app's |
| `domain/` | `timer_words` (time left, text of a round button), `presets` |
| `application/` | `TimerSession`: start preset, recent or custom, pause, cancel, time left as text and share; does not remember a length that is a preset. `remember_length()` is false when it was not saved |
| `infrastructure/` | None: the service keeps the recent lengths, order and limit included |
| `ui/` | `timer_screen` (switches views), `idle_view`, `running_view`, `custom_page` |
| `web/` | None |

- The screen must also react when the countdown ends while it is open. Polling the service every 200 ms is enough, and what the old page does now.
  The page changes up to 200 ms after the ring page opened, below it, so nobody sees it. While something else rings first, a timer that ended
  stays `Running` with nothing left.
- The sub-page's wheels live in today's static pointers, cleared by `LV_EVENT_DELETE`, which the contract forbids.
  "Start" can read the wheels through its own event data; otherwise see "a sub-page that tells its owner it is gone" in `group-clock.md`.
- Missing in `ui_kit`: wheels and wheel page, action pill, icon pill, toast, round button, digits. All in `group-clock.md`.

## 7. Tests and faults

Corner cases:
- Zero seconds, 1 s, 23:59:59, more than that; each preset; custom equal to a preset
- Recents: empty, one, three, a fourth, an equal one at each place, saved file cut off or with too large values, write fails
- Ends while running, while paused (must not), while the app is closed, while the custom page is open (not possible today: it opens only in idle), at the same tick as an alarm
- Pause at 1 ms left; resume after days; tick wrap during a run; end time more than 2^31 ms away (24 h is not, 86.4 M)
- Rounded up: 60,000 ms is "01:00", 59,001 "01:00", 1 ms "00:01", 0 "00:00"
- Cancel, pause and resume twice; start while one runs (the page cannot, the service must say)
- Closed and opened at each state; closed with the custom page open; opened while the ring page shows

Faults of today:
1. Gone with the service: an alarm due in the same 250 ms replaced the timer's ring page. Now the timer rings first, then the alarm.

## 8. Screenshots

- `timer-0.png`: presets and the top of "Custom", no recents. `timer-1.png`: the same, scrolled to the end. Equal in both runs.
- Missing: "Recent" with 1 and 3 buttons and each text form; custom page; "Pick a time first"; running, paused, with hours; ring page
  "Timer done". Take them with `baseline/program`. The recents can be set beforehand in the test card's `settings.json`
  (`"timer_recent":[5400,302,3910]`, see `tools/make_test_card.sh`). Running views change every second.
