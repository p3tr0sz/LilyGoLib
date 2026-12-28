# Power: inventory

Paths are relative to `examples/factory`. Read at commit 9d3868c. Nothing was built or run.

## 1. Files
- `ui_power.cpp`, 394 lines: the whole app. The watch uses `:134-197, 324-353`; the rest is for other boards.
- Description: `shell/old_apps/tool_apps.cpp:37-42` (shared with Help, Settings, Monitor, Terminal and others).
- HAL, shared: mode `hal_interface.cpp:4025-4040`, sleep `:4078-4094`, tips `:5851`; below it
  `src/LilyGoWatchUltra.cpp:868-1054`.
- Press and hold: `ui_kit/hold_to_confirm.cpp`, through `ui_require_hold_hint()` in `ui_watch_pages.cpp:1429-1442`.
- **Twin:** the power menu in `ui_main.cpp:270-574` has a copy of the last screen and of the actions. Not part of the app.

## 2. What a person notices
Watch, one page with three large rows (`:342-352`):

| Row | How | Then |
|---|---|---|
| Power off | hold 0.8 s; a short tap shows "Hold to power off" | "Powering off...", 1 s, off |
| Sleep | **a plain tap** | "Entering deep sleep...", 0.5 s, deep sleep |
| Restart | hold 0.8 s; a short tap shows "Hold to restart" | "Restarting...", 0.3 s, restart |

- While held, a light fill runs across the row; lifting early or moving more than 20 px takes it back
  (`hold_to_confirm.cpp:10` and `hold_press.*`). Haptic at the end of the hold and again by the action (`:156, 173, 182`).
- Last screen (`:134-151`): black, picture `img_poweroff` in the middle, white text 18 px at the bottom.
- Waking from Sleep starts the watch anew (deep sleep): power key or BOOT. The card is unmounted, audio stopped.
- Back: closes the page (`:190-197`). Nothing saved, nothing goes on after closing.
- Opened from the app list and from the battery corner of the watch face (`ui_watch_face.cpp:100`).

By kind of power-off (`hw_get_power_off_mode`); the Ultra has the first one, the simulator too:
- Shutdown: as above.
- Ship mode (pager): first row "Ship mode", line above "Unplug USB-C to use ship mode" (warning colour) or
  "Ready: hold Ship mode", renewed each second (`:92-97, 333-341`). With USB: message "Ship mode unavailable" /
  "Disconnect USB-C, then try again." (`:159-163`). "Entering ship mode...", 0.6 s.
- Deep sleep only: hint "Hold to power off, BOOT wakes", no Sleep row.

Other boards (`:199-322, 355-374`): overview card (title, tips, "CTRL <name>", status) and three buttons of 72 px with a
second line. There a tap acts at once: `ui_require_hold` does nothing (`ui_watch_pages.cpp:1452-1461`).

Simulator: after the last screen nothing happens. The main screen is destroyed, so the simulator must be started again.

## 3. What it holds
- Static: 3 pointers and a timer (`:11-14`). The timer (1 s) only in ship mode.
- A callback on `LV_EVENT_DELETE` of the page (`:328`), forbidden under the contract.
- Each hold row holds its own small state (`lv_malloc`, `hold_to_confirm.cpp:156`).
- No buffers, files, tasks or radios.

## 4. Web and others that do the same
- `POST /api/system/reboot` (`web_core.cpp:1210`, `web_transport_esp.cpp:471`), the restart after an update
  (`restart()` in `services/firmware_update/esp/firmware_slots_esp.cpp`).
- Power menu: long press of the power key (`hal_interface.cpp:2419`), F2 in the simulator. Rows "Power Off", "Restart",
  "Sleep" in another order and look; "Hold to confirm, swipe right to cancel". **Its Sleep shows no last screen** (`ui_main.cpp:369-373`).
- Low battery (`services/power/low_battery.*`, `shell/low_battery_page.*`): a page that counts down, then the same as "Power off".
  The last screen, the delay and the power-off of all three are one function, `ui_switch_off()` in `ui_last_screen.cpp`.

## 5. Under the contract
- id `power`, name "Power", category Tools, icon `img_power`, frame TitledPage. No resources, buffers or minimum.

## 6. Split
- domain: from {kind of power-off, USB} to rows, texts, hints and delays.
- application: "do this action": can it be done, last screen, action.
- infrastructure: adapter to the power service.
- ui: `power_screen` (watch) and one for other boards.
- web: none; the reboot route can use the same service.

Missing:
- **"Leave the watch"** in the shell or a service: last screen, delay, action. The app may not clean the active
  screen: it would delete the shell's page while the app's own callback runs. One piece of code for the app, the power
  menu and the low battery. Still to decide in the contract: is the open app
  closed first (files, radios) or not, as today?
- **`services/power`**: kind, can it shut down, USB, shut down, sleep, restart; the simulator only notes the action, so a
  test can check it and the simulator lives on.
- ui_kit: the menu row (comes with `unit/ble-scanner`), hold **with the hint as a toast** (`ui_require_hold_hint` is still
  in ui_watch_pages.cpp and needs `ui_toast` and `ui_swipe_back_is_moving`), message box, haptic, secondary text colour,
  caption font.

## 7. Corner cases and faults
The known fault: a back swipe that was too short and began on "Restart" counted as a hold and restarted the watch
(2026-12-25). Fixed in `ui_kit` by `unit/hold`, which is merged. **Still open: check on the real watch.**
A rewrite must use the same `hold_to_confirm()`, not an own copy.

Tests: `tools/hold_rows_test.mjs` covers tap, swipes of 8 to 420 px, slow and sloping ones, and holds on the two rows.
It finds them at y=110 and y=310, so keep the places. Add:
- Sleep by tap; a swipe beginning on Sleep does **not** put the watch to sleep (no test today).
- Closing during a hold; page covered during a hold; USB in and out in ship mode; 20 times open and close.
- The action is called once, also with two fast taps on Sleep.

Faults:
- No memory for the hold state: `hold_to_confirm()` returns silently (`hold_to_confirm.cpp:156-157`) and a plain tap powers
  off or restarts. Rare, but the wrong side to fail on.
- A row whose page is hidden while it is held still acts ("Known problems").
- Encoder in the simulator: the fill stays when the focus moves away.
- No check for a firmware update, a transfer or a recording before off, sleep or restart. By code, not tried.
- If shutting down or sleeping comes back, the screen is already gone and the watch looks dead. Not sure when this happens.
- "Simulator only, seen once: the UI hung for good after Power opened" (LVGL's pool was used up).
- The summary promises charge, voltage and details; the watch page shows none.

Questions for the user:
1. Sleep on a plain tap restarts the watch at waking. Hold for it too?
2. Warn or refuse during an update, a file transfer or a recording?
3. Same last screen for Sleep in the menu and in the app?
4. Correct the summary, or show battery values?

## 8. Baseline
- `power-0.png`: the three rows. Not shown: hint, fill, last screens, ship mode, other boards, the power menu.
