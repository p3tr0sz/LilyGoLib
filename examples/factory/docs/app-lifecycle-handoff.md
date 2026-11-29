# App lifecycle refactor — handoff (2026-11-29)

Plan: [`app-lifecycle-plan.md`](app-lifecycle-plan.md) (status line, "Done as" notes per step,
"Findings outside the steps"). Design: [`app-lifecycle-design.md`](app-lifecycle-design.md).

## Where things are
- **`refactor/app-lifecycle`** (off `dev`, not merged into it; `dev` has not moved since, so it
  fast-forwards): Steps 0–10, 14, 15, the Wi-Fi gate groundwork and `ui_job_queue`, incl. the merged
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
- Track branches `refactor/app-lifecycle-{audio,nfc,wifi}` and `wip/ui-job-queue` are merged; their
  worktrees in `/Users/piotrbartkiewicz/Development/lifecycle-wt/` can go: `git worktree remove
  <path>` for each LilyGoLib and LilyGoLib-PlatformIO worktree, then delete the folder. The `wifi`
  one holds the local TSan env (below, uncommitted) and has `wip/ui-job-queue` checked out.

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
2. **Step 12 — Wi-Fi yields to Bluetooth watch apps** (the split policy the user chose): add a part
   `wifi_yields_to_bluetooth` in front of the stack in `lifecycle/resources/bluetooth_resource.cpp`
   (`s_bluetooth_app_parts`): acquire refuses while a web Wi-Fi tool holds the radio
   (`tools_wifi_claim` owner → "Stop <tool> first."), else `resource_gate_hush(&wifi_gate,
   "Bluetooth", …)`; release unhushes. Publish `system.wifi.pausing {app}` before the link goes
   down. The web BLE tools keep `bluetooth_web_tool_resources` (stack only, Wi-Fi stays up). Sim
   test: open BLE Scanner → `gates["Wi-Fi"].hushes == 1`, close → 0, refused while a claim is held.
3. **Step 13 — Wi-Fi apps declare `require`** on the gate; the quick-settings toggle as a persisted
   want (driver off when nobody wants Wi-Fi) is a visible change: confirm with the user first.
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
- **Wi-Fi / web:** boot with and without a saved network (`stack=6144 socks=4`, fallback AP after
  ~20 s), "Set up from phone", quick-settings toggle, idle-off, each security tool, mirroring +
  file listing together (4 sockets).

## Known risks and findings
- **Data races TSan still reports (pre-existing, none in LVGL):** the web security tools' routes
  (Sniffer, Airspace, Sentinel, Deauth flood, Beacon spam, Evil Portal: start/stop/status) write and
  read the state their UI-thread `tick` uses without a shared lock, some of it `std::vector<std::string>`
  (the deauth/beacon campaigns) — the same on the watch (httpd task vs UI task). Fix by making the
  routes' state changes `web_ui_call` jobs, or a lock per tool. Minor: `lifecycle_json` reads
  `hw_current_app()` (a static buffer) off the UI thread; the simulator's `web_transport_stop` sets
  `s_listen_fd` while `accept_thread` reads it.
- Audio start needs a free 16.7 KB internal block: with Bluetooth up a beep/track can be dropped
  (logged). FIDO builds: the web FIDO2 route is tight on the fixed 6 KB httpd stack.
- The LilyGoLib library powers the NFC chip on again at boot and at every screen wake
  (`src/LilyGoWatchUltra.cpp`); `LilyGoNfc` (9.9 KB) to PSRAM deferred to a device-checked commit.
- `tlora_pager` doesn't build (pre-existing: `ui_nucleo_tools.cpp` without `FACTORY_WEB`,
  `ui_nrf24.cpp`). Busy lists now match the names the watch shows (fixed).
- Claude Code settings: `~/.claude/settings.json` now allows all Bash with prompts kept for
  `git push`, `reset --hard`, `clean`, `branch -D`, `rm -rf` and flashing; `sudo` denied.
