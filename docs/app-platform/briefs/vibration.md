# Inventory: Vibration (`vibration`)

Read on 2026-12-26, `feat/app-platform` 9d3868c, before `services/haptics/` was built: the lines in `hal_interface.*` have moved since. **Built on 2026-12-27 in `apps/vibration/`:** sections 1 to 3 and the faults in
section 7 are about the app before that. Paths are below `examples/factory/`. `V` = `ui_vibration.cpp` (110 lines).

## 1. Files

| What | Where |
|---|---|
| Whole app | V |
| Chosen effect, saved | `hal_interface.cpp:33-35`, :50, :75, :143-149, :403, :579, :638, :2391-2393 (at start), :4914-4930; `hal_interface.h:1266-1270` |
| Vibrating, used by the whole firmware | `hal_interface.cpp:2313-2323`, :4868-4912; `hal_interface.h:1250-1280` |
| Driver | `src/LilyGoWatchUltra.cpp:363-381`; the same functions for the other boards |
| Row that opens a level page | `ui_watch_pages.cpp:1202-1391` |
| Switch "Vibration" in Settings (not this app) | `ui_sys.cpp:1089-1106`, `hal_interface.cpp:2586-2596` |
| Description | `shell/old_apps/hardware_test_apps.cpp:37-46`, `shell/tests/app_table.h:212` |

## 2. What a person notices

Left out without a DRV2605 (`services/board/left_out.h:168`), and not listed when the chip does not answer (`board_has_vibration_motor()`,
`services/board/hal/board.cpp:40`). Two looks, chosen by `FACTORY_WATCH_UI`:

**Watch** (V:63-77)
- Card "Tap feel": row "Effect  1 >" and a pill "Play". Under it, small and grey: "Taps use this effect. Settings > Vibration turns them off."
- The row opens a page "Effect": minus, the number, plus, and a bar. Range 1 to 117. Minus and plus go in steps of 6 (116 / 20,
  `ui_watch_pages.cpp:1251-1255`), so they do not reach every number; the bar does. Holding repeats.
- The effect is taken and saved with each change. A tap on minus or plus vibrates with the new one (`ui_watch_pages.cpp:1274`); holding and the bar do not.
- "Play" plays it once. With Settings > Vibration off it does nothing and says nothing (`hal_interface.cpp:4871-4873`).
- A failed save is not shown: there is no status line here (V:17-26 finds no label).

**Other boards** (V:79-96), pager and T-Watch S3
- Card "DRV2605": "Driver  Online" (always, fixed text), "Selected  Effect 1", status "Ready", then "Saved" (accent), "Save failed" (warning) or "Playing" (stays until the next change).
- Card "Effect": slider "Waveform" 1 to 117, row "Preview" with the button "Play". Card "Library": "Waveforms  1 - 117", "Storage  Persistent".

Both: title "Vibration", back closes. **Saved:** `haptic_effect` in `settings.json`, flash and card; out of range reads as 1. Afterwards every tap
vibration of the firmware uses it: 74 calls of `hw_feedback()` in 26 files, and the keyboard of the pager (:2363-2372).
START, STOP, SUCCESS, FAILURE and ALERT have fixed effects 17, 27, 10, 12, 15 (:4892-4898) and do not change.

In the simulator nothing vibrates, and the value is not saved by this app but with the next other setting (:4924-4929).

## 3. What it holds

- Static: 3 pointers, 12 bytes; the effect and the switch in the settings.
- No timer, task, buffer or file of its own. The motor chip belongs to nobody; its power is switched off in light sleep and on again after (`src/LilyGoWatchUltra.cpp:769`, :831).
- Each change writes the whole `settings.json` to flash and card on the UI thread, also at each step while the bar is dragged (V:28-34, `hw_config.cpp:139-151`).

## 4. Web and others

- No route of its own. `POST /api/notify` with `vibrate` uses TAP, FAILURE or ALERT by level (`web_tools_hw.cpp:84-90`), so level "info" vibrates with the chosen effect.
- The effect is not in `GET/PATCH /api/settings` (`web_core.cpp:617-700`).

## 5. Description under the contract

`"vibration", "Vibration", "Choose how a tap feels.", AppCategory::Tools, &img_tools`, `TitledPage`, `is_available = board_has_vibration_motor`, or never
with `EXCLUDE_DRV2605`. No resources, no buffers, needed memory 0. `create()` hands the screen the service by reference and the text of the note.

One look, decided by the user on 2026-12-26: every board gets the watch's screen, if it works in `emulator_twatchs3` and
`emulator_lora_pager`. If it does not, report it; a second look needs a decision. What only the other boards show today (section 2:
driver, selected effect, status line, library) goes away, so no board says "Saved" or "Save failed" any more.

## 6. Proposed split

The smallest form of the contract ("A small app is small" in [the plan](../../next-step-sd-apps-and-memory.md)):

| Part | Content |
|---|---|
| `vibration_app.cpp` | The description and `create()` |
| `ui/` | One screen, `vibration_screen`: card "Tap feel", row "Effect", pill "Play", the note. It uses the public header of `services/haptics/` itself |
| `tests/lvgl/` | Works the screen with a service of the test, and closes it with `closes_properly<Screen>()`: just opened, after another effect, after "Play" |
| `tests/vibration_screen_test.mjs` | For the level page, which `tests/lvgl/` does not have: `emulator_watch_ultra` closes it with back and not the app, the next back closes the app, and the simulator quits cleanly while it is open. As `apps/qr-code/tests/qr_code_screen_test.mjs` does with its list, and `apps/ble-scan/tests/ble_scanner_screen_test.mjs` when it quits |
| The same test | It also takes over the cases of `review-tests/haptics/haptics_on_the_simulator.mjs`, because nothing tests the way of `services/haptics/` to `settings.json`: an effect is saved and there after a restart, a refused write is used and written along later, the switch in Settings, alert with the switch off. The simulator prints `[haptics] effect <n>`; `withWatchOn()` in `tools/fresh_watch.mjs` needs a way to read that |
| `tests/no_screens.cpp` | Empty stand-ins for `create_vibration_screen()` and the function that returns the service |

- No `domain/`, `application/`, `infrastructure/` or `web/`: there is nothing to calculate, no state beyond the widgets, and no route.
- **`services/haptics/` is built, by a unit of its own** (B3 in [`contract-review.md`](contract-review.md), section 7). The agent starts when
  B1 and B2 are merged too. `hw_feedback()` and `hw_haptic()` call the service, and stay until the old apps are gone.
- What this app uses of `services/haptics/haptics.h`, through a `Haptics &` that `create()` gets from `haptics()`:
  - `tap_effect()`, and `choose_tap_effect(effect)`: false when it could not be saved; the effect is used all the same, and choosing it again tries again
  - `FIRST_TAP_EFFECT` and `LAST_TAP_EFFECT`, 1 and 117, for the level row
  - `try_tap_effect(effect)` for each step while the level moves, and `choose_tap_effect()` once at the end; the level page itself plays the tap
  - `play_tap_effect_although_off()` for "Play", silent while the display is off
- `Haptics` is an interface: the screen's test derives its own from it, which counts what is played and refuses to save.
- For the test on the simulator: it prints `[haptics] effect 10` on its output for each vibration, and `choose_tap_effect()` writes `settings.json` there too.
  Writing fails when `config/settings.json.tmp` in its flash folder is a folder.
- "Play" vibrates even when vibration is off in Settings (decided by the user on 2026-12-26).
- **The note** is "Taps use this effect. Settings > Vibration turns them off." on the Ultra. The S3 and the pager have no such setting
  (`ui_sys.cpp:1074`), so there it is only "Taps use this effect." `create()` picks the text, once, with `FACTORY_WATCH_UI` of
  `services/board/board.h`, as the pilots pick their screen there. The screen shows the text it gets and does not know the board.
- `ui_kit/` has everything: `ui_create_card_slider()` and `ui_create_card_button()` (`cards.h`) become the level row and the action pill
  on the watch by themselves (built with `LevelRow`; "Play" is `ui_create_card_button()`, as the encoder of the pager reaches no pill); `UI_COLOR_TEXT_SECONDARY` is in `theme.h`, `ui_caption_font()` in `fonts.h`.

## 7. Tests and faults

Corner cases (those of the service are tested in its own unit):
- Effects 0, 1, 117, 118, 255; saved value missing or out of range; write refused (value is used)
- Play while the switch is off (it vibrates), while muted, without a chip
- `play(kind)` leaves the chosen effect as it was; ALERT comes through with the switch off, but not while muted
- Same value again: no message, no second write. Closed with the level page open (only in the simulator, section 6); opened again shows the saved value
- The screen at 1 and 117, on every board

Faults of today:
1. Dragging the bar or holding plus writes flash and card for each step. Wear, and the UI thread waits for it. How long: not measured.
2. "Play" does nothing when Settings > Vibration is off; the note under it only hints at that.
3. A failed save is not shown on the watch.
4. The summary in the list and in Help says it tests the motor's patterns, the app chooses how a tap feels. "Driver Online" on other boards is fixed text.

## 8. Screenshots

- `vibration-0.png`: the watch's page with effect 1. Equal in both runs.
- `vibration-effect.png`, `-effect-plus`, `-effect-dragged`, `-after-effect`, `-played`: the level page, made with the old program and the steps in
  `tools/app_screens/vibration.json`. Equal in two runs.
- Missing: the whole look for other boards (needs `emulator_twatchs3` or `emulator_lora_pager`; there is no old program of these in `baseline/`).
