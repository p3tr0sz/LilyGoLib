# App lifecycle refactor — handoff (2026-11-29)

Plan: [`app-lifecycle-plan.md`](app-lifecycle-plan.md) (status line, "Done as" notes per step,
"Findings outside the steps"). Design: [`app-lifecycle-design.md`](app-lifecycle-design.md).

## Where things are
- **`refactor/app-lifecycle`** (off `dev`; `dev` = `fc93cf4`, later steps fast-forward it again):
  Steps 0–10, 12–15, the Wi-Fi gate groundwork and `ui_job_queue`, incl. the merged
  audio, NFC, Wi-Fi and `wip/ui-job-queue` branches. Verified at `baa9d5a`: host tests 101/101
  (`examples/factory/tools/run_lifecycle_host_test.sh`), `twatch_ultra` + `emulator_watch_ultra`
  build (flash 63.7 %, static RAM 130436 B), simulator `web_api_test.mjs` 465/465 on fresh
  simulators: 3/3 on the merge, 10/10 with the suite's Sentinel wait (below), 8/10 before it (2 ×
  464: that timing), 2/2 under TSan; no crash in any of them. Mock 417/417.
  Nothing has run on a watch yet.
- **`ui_job_queue` (merged):** `web_ui_call` takes back a by-reference job that timed out (41
  callers moved); `web_ui_run` stays for fire-and-forget jobs.
- **The simulator segfault is fixed — it was not `ui_job_queue`.** A ThreadSanitizer build of the
  simulator (below) showed `POST /api/_dev/presence-csi` stepping the CSI detector on the web
  request's thread: a triggered presence alarm called `web_hw_notify` → `ui_msg_pop_up` →
  `lv_msgbox_create` and `lv_display_trigger_activity` there, so LVGL allocated from two threads at
  once and its TLSF heap broke (the UI-thread crash in `lv_tlsf_malloc`). Simulator-only: on the
  watch `presence_tick` steps it on the UI thread. Fix `56584c6`: the hook feeds and steps inside
  `web_ui_call`. TSan before: 5 races with LVGL off the UI thread; after: 0 in 2 suite runs. The
  WIP branch crashed 2 of 4 runs vs the main branch 0 of 16, so the queue only changed timing.
- **Sentinel's simulator scan runs in its own task now** (`786fe94`), as on the watch, instead of
  3 s on the UI thread. It only happens in ~1 of 4 suite runs (the 1 s tick must land in Sentinel's
  ~250 ms window); a scan in flight outlives the stop and holds Bluetooth for up to 3 s, so the
  suite now waits for `scanning:false` after stopping Sentinel (the inline scan hid this by blocking
  the UI thread).
- Track branches `refactor/app-lifecycle-{audio,nfc,wifi}` and `wip/ui-job-queue` are merged and
  deleted (also `origin/wip/ui-job-queue`), and their worktrees (`lifecycle-wt/`) removed.
  `dev` was fast-forwarded to `refactor/app-lifecycle` at `fc93cf4` (2026-11-29, user's call).

### ThreadSanitizer build of the simulator (how the crash was found)
In a LilyGoLib-PlatformIO checkout add an env (local, not committed) and a two-line extra script:
```ini
[env:emulator_watch_ultra_tsan]
extends = env:emulator_watch_ultra
extra_scripts = pre:support/sdl2_paths.py
  pre:support/openssl_paths.py
  post:support/sdl2_build_extra.py
  post:tsan_link.py            ; Import("env"); env.Append(LINKFLAGS=["-fsanitize=thread"])
build_flags = ${env:emulator_watch_ultra.build_flags}
  -fsanitize=thread
  -g
```
A clean build takes ~40 s. Run it with `TSAN_OPTIONS="halt_on_error=0 log_path=<dir>/tsan"`; look
for reports where a thread other than the main one has `lv_*` frames.

## Next steps, in order
1. ~~Fix and merge `wip/ui-job-queue`~~ — done (above).
2. ~~Step 12 — Wi-Fi yields to Bluetooth watch apps~~ — done (plan, Step 12 "Done as"): a
   Bluetooth watch app pauses Wi-Fi (refused with "Stop Wi-Fi Sniffer first." while a web Wi-Fi
   tool holds the radio), the desktop gets `system.wifi.pausing {by, app}` and a tray note, the
   web BLE tools keep both radios. Not covered: the ESP-NOW link (`web_tool_link`) and the Wi-Fi
   watch apps don't claim the radio, so a pause cuts the link off; nothing refuses a Wi-Fi tool
   claim during a pause (no path reaches one now: the desktop's link is down, one app at a time).
3. ~~Step 13 — Wi-Fi apps require Wi-Fi; the saved Wi-Fi switch~~ — done (plan, Step 13 "Done
   as"). The user chose "off unless still needed": the tile's off gives back only its own want; the
   web desktop keeps the radio while it runs (on its own access point, as with no network), Wi-Fi
   apps while open; the station rejoins only while the switch is on.
4. **Step 16 — cleanup** after a device run: lower `lifecycle_log`'s serial level
   (`lifecycle/platform/lifecycle_platform_esp.cpp`, ESP_LOGE now) and set ble_guard's thresholds
   (36 KB free / 12 KB block) from the measured cost.

## Device checklist (no watch was connected)
Read `GET /api/logs` (or serial) and `/api/monitor` `mem.heap_internal_free/largest`.
- **Bluetooth:** open/close BLE Scanner 20×: "open …"/"ble: started …"/"ble: stopped …"/"close …
  (±N since open)" lines, RAM back within ±1–2 KB; note the stack's cost (Step 0's open item). Low
  RAM shows "Can't open BLE Scanner" instead of a reboot. Watch Sentinel; web BLE scan alone and
  with BLE Scanner open (503 busy). BLE HID (T-Deck/Pager builds only; compiled out on the Ultra):
  pair, type, close, reopen.
- **Audio:** the audio agent's 14-point list is in its plan note (Step 10): boot sound, beeps,
  Player pause > 10 s, Net Radio, "audio worker exits after 10 s idle", RAM back ~16.7 KB, sleep
  while playing.
- **NFC:** read a card, NFC Card share/replay, "NFC stopped and powered off" on close, web scan
  stops when an NFC app opens, 503 while one is open.
- **Wi-Fi pause (Step 12):** with the desktop open, open BLE Scanner: the desktop shows "Wi-Fi
  paused" (tray) and "Wi-Fi is paused while BLE Scanner is open…" (banner); logs `wifi: paused
  for 'BLE Scanner' (Bluetooth)`, then `ble: started`; `/api/monitor` after closing: RAM back,
  `wifi: back after 'BLE Scanner'`, the saved network rejoined, the desktop reconnects without a
  PIN. Note the internal RAM gained while paused. An automation rule fires during the pause.
  With the web Sniffer running, BLE Scanner shows "Stop Wi-Fi Sniffer first." and Wi-Fi stays.
- **Wi-Fi switch (Step 13):** with the web desktop off (Settings), turn the tile off: the radio
  goes off (`/api/monitor` shows the RAM come back), the tile stays off after a reboot and the
  watch doesn't rejoin; WiFi/Analyzer/a Security app still scan while open, and the radio is off
  again after closing. With the web desktop on, off leaves the network and the desktop falls back
  to its own access point (~20 s). Joining from the WiFi app, an NFC tag or phone setup turns the
  tile on. A watch upgraded from before the switch boots with it on (no `wifi_switch.json`).
- **Wi-Fi / web:** boot with and without a saved network (`stack=6144 socks=4`, fallback AP after
  ~20 s), "Set up from phone", quick-settings toggle, idle-off, each security tool, mirroring +
  file listing together (4 sockets).

## Known risks and findings
- **The web security tools' data races are fixed** (2026-11-29, found/verified with the TSan build
  above). The state of Sniffer, Airspace, Deauth Flood, Beacon Spam and Evil Portal lives on the UI
  thread (that is where their `tick`/`second` run), so each HTTP route now does its state read/change
  inside `tools_on_ui(r, [&]{…})` (a new `web_tools` helper around `web_ui_call`, which answers 503 if
  the UI thread is busy > 3 s) and keeps the body read and the response on the server task; the Evil
  Portal captive handler does the same through `web_ui_call`, with `s_active` made atomic for its
  server-task fast path. Sentinel already guarded everything with `s_dev_mx`; only its `s_active` (read
  off the lock by the tick, scan task and dev hook) was made atomic. The tools' worker threads
  (promiscuous callbacks, the deauth/sentinel scan tasks) already used their own mutexes. TSan over two
  full suite runs now shows none of the six `web_tool_*` files. Host 108, sim 485/485, mock 417/417,
  UI 202/202, `twatch_ultra` flash 63.9 % (RAM unchanged). Not run on a watch.
- **`crash_record` is fixed** (2026-11-29): `hw_current_app()`/`hw_crash_note_app()` now guard
  `crash_record.app` with a mutex and `hw_current_app()` returns a per-thread copy, so the web server
  task can read the open app's name (every `tools_busy` call, `lifecycle_json`) while the UI thread
  writes it (`menu_show`). The crash-path readers stay lock-free (terminal / boot-only). `twatch_ultra`
  builds (thread_local + `std::mutex` on ESP32; flash 63.9 %, RAM unchanged); TSan clean over two runs.
- **One TSan race still open, simulator/dev only (never on the watch):** `s_stack_holders` — the
  `/api/_dev/resources` dev hook (`web_tool_lifecycle_dev.cpp`, `#ifndef ARDUINO`) reads
  `resource_counter_holders` off the UI thread while a web BLE scan task acquires the counter. Not
  compiled into the firmware. Fix if wanted by making `resource_counter_t::count` atomic (touches the
  block's host tests). The sim transport's `s_listen_fd` (`web_transport_posix.cpp`) is also sim-only.
- Audio start needs a free 16.7 KB internal block: with Bluetooth up a beep/track can be dropped
  (logged). FIDO builds: the web FIDO2 route is tight on the fixed 6 KB httpd stack.
- The LilyGoLib library powers the NFC chip on again at boot and at every screen wake
  (`src/LilyGoWatchUltra.cpp`); `LilyGoNfc` (9.9 KB) to PSRAM deferred to a device-checked commit.
- `tlora_pager` doesn't build (pre-existing: `ui_nucleo_tools.cpp` without `FACTORY_WEB`,
  `ui_nrf24.cpp`). Busy lists now match the names the watch shows (fixed).
- Claude Code settings: `~/.claude/settings.json` now allows all Bash with prompts kept for
  `git push`, `reset --hard`, `clean`, `branch -D`, `rm -rf` and flashing; `sudo` denied.
