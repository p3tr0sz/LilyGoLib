# App lifecycle refactor — handoff (2026-11-29)

Plan: [`app-lifecycle-plan.md`](app-lifecycle-plan.md) (status line, "Done as" notes per step,
"Findings outside the steps"). Design: [`app-lifecycle-design.md`](app-lifecycle-design.md).

## Where things are
- **`refactor/app-lifecycle`** (pushed): Steps 0–10, 14, 15 and the Wi-Fi gate groundwork, incl. the
  merged audio, NFC and Wi-Fi tracks. Verified at `855111f`: host tests 95/95
  (`examples/factory/tools/run_lifecycle_host_test.sh`), `twatch_ultra` + `emulator_watch_ultra`
  build (flash 63.7 %, static RAM 130436 B), simulator `web_api_test.mjs` 465/465, mock 417/417.
  Nothing has run on a watch yet.
- **`wip/ui-job-queue`** (on top of it, not merged): `lifecycle/ui_job_queue` + `web_ui_call`, the
  fix for `web_ui_run` running a timed-out `[&]` job later against a returned frame (41 callers
  moved). Host 101/101, both builds OK, but **the simulator segfaults** in `web_api_test.mjs`'s
  "sentinel and nearby peers" section. Lead: in the simulator Sentinel's scan runs inline on the UI
  thread for 3 s (`web_tool_sentinel.cpp` `sentinel_second` → `scan_task`), so calls time out
  there; check `ui_job_call`'s take-back path (a job not found in the queue → `erase(end())`?) and
  any `web_ui_call` made from the UI thread. Repro: build the simulator on that branch and run the
  suite (`--dev-pin`) against it.
  **Backtrace (macOS crash report `~/Library/Logs/DiagnosticReports/program-2026-11-29-141515.ips`,
  symbolicated with `atos` against that run's binary):** SIGSEGV on the UI thread in LVGL's TLSF
  allocator — `remove_free_block` ← `block_locate_free` ← `lv_tlsf_malloc` ← `lv_realloc` ←
  `find_track_end` (flex layout) ← `lv_obj_update_layout` ← `lv_display_refr_timer` ←
  `lv_timer_handler` ← `hal_loop`. So LVGL's heap was already corrupted earlier: look for LVGL
  being touched off the UI thread, or a write through a dangling pointer, on a path that behaves
  differently once a timed-out `web_ui_call` is taken back (its caller then runs on with results
  the job never filled in). Next: a simulator build with `LV_USE_ASSERT_MEM_INTEGRITY` /
  `-fsanitize=address`, and check each migrated caller's use of its results after a `false`.
  **Intermittent:** re-running the suite on the WIP build gave 465/465, crash, 465/465 (2 crashes in
  4 runs in all), while the main branch passed every run (~6). Every migrated caller was checked:
  none touches LVGL off the UI thread after a `false`, and a taken-back job writes nothing. So
  suspect a latent race that the change only makes likelier. First run the main branch's suite ~10
  times to see whether it ever crashes too, then the sanitizer/integrity build.
- Track branches `refactor/app-lifecycle-{audio,nfc,wifi}` are merged; their worktrees in
  `/Users/piotrbartkiewicz/Development/lifecycle-wt/` can go: `git worktree remove <path>` for each
  LilyGoLib and LilyGoLib-PlatformIO worktree, then delete the folder.

## Next steps, in order
1. **Fix and merge `wip/ui-job-queue`** (above). Step 2 depends on it: taking the web link down
   runs `httpd_stop` on the UI thread while a request may wait in `web_ui_run`.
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
- Audio start needs a free 16.7 KB internal block: with Bluetooth up a beep/track can be dropped
  (logged). FIDO builds: the web FIDO2 route is tight on the fixed 6 KB httpd stack.
- The LilyGoLib library powers the NFC chip on again at boot and at every screen wake
  (`src/LilyGoWatchUltra.cpp`); `LilyGoNfc` (9.9 KB) to PSRAM deferred to a device-checked commit.
- `tlora_pager` doesn't build (pre-existing: `ui_nucleo_tools.cpp` without `FACTORY_WEB`,
  `ui_nrf24.cpp`). Busy lists now match the names the watch shows (fixed).
- Claude Code settings: `~/.claude/settings.json` now allows all Bash with prompts kept for
  `git push`, `reset --hard`, `clean`, `branch -D`, `rm -rf` and flashing; `sudo` denied.
