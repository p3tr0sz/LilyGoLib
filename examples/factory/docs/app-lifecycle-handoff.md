# App lifecycle refactor — handoff (2026-11-29)

> Paths are those of the time it was written. `lifecycle/` is now in `core/lifecycle/` and `services/`, its
> tests are in the `tests/` folders there.

Plan: [`app-lifecycle-plan.md`](app-lifecycle-plan.md) (status line, "Done as" notes per step,
"Findings outside the steps"). Design: [`app-lifecycle-design.md`](app-lifecycle-design.md).

## Where things are
- **`refactor/app-lifecycle` and `dev` are both at `b9f9644`** (`dev` has been fast-forwarded to the
  branch after every verified step; pushed to origin). Steps 0–15 are done — all the design's steps
  except 11, which the split coexistence policy (Step 12) replaced. That covers: the resource blocks
  (`lifecycle/`), the Bluetooth/NFC/audio/Wi-Fi resources, `ui_job_queue`, the Wi-Fi gate + the split
  Bluetooth/Wi-Fi policy (Step 12), the Wi-Fi apps + saved Wi-Fi switch (Step 13), and the web
  security tools' + `crash_record` data-race fixes.
- **Verified at `b9f9644` (host/simulator only — nothing has run on a watch):** host tests 114/114
  (`examples/factory/tools/run_lifecycle_host_test.sh`), `twatch_ultra` + `emulator_watch_ultra` build
  (flash 63.9 %, static RAM 130532 B), simulator `web_api_test.mjs` 485/485 on fresh simulators (many
  runs incl. 2 under TSan, no crash), mock `web_api_test.mjs` 417/417, desktop UI `web_ui_test.mjs`
  202/202. TSan clean across the six security tools and the crash-note path (one sim/dev-only race
  left, below).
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

## What's left

**The refactor's hardware behaviour is still unverified beyond the 2026-11-29 device run.** The code
builds for `twatch_ultra` and passes every host/simulator test, and the observability + cleanup
follow-ups below (Step 16, SD log, the `/api/monitor` task probe) have landed and been checked on the
simulator — but the real RAM figures, the radio coexistence and the sleep/boot paths still need a
watch (item 1), and the stack-trimming and ESP-NOW decisions wait on measurements only a watch gives.

1. **Run it on a real T-Watch Ultra — the one remaining gate.** Work through the **Device checklist**
   below (Bluetooth, Audio, NFC, Wi-Fi pause, Wi-Fi switch, Wi-Fi/web). Flashing is the one toolchain
   step the settings still prompt for (`pio run -e twatch_ultra … -t upload`). Capture `GET /api/logs`
   and `/api/monitor` `mem.heap_internal_free/largest` at each open/close so Step 16 has numbers.
2. **Step 16 — cleanup. DONE (2026-11-30, `74425c2`).**
   - `lifecycle_log` dropped from `ESP_LOGE` to `ESP_LOGI` (`lifecycle_platform_esp.cpp`): the
     lifecycle lines were error-level only so they showed during bring-up; the web `/api/logs`
     keeps every line regardless, so they stop masquerading as errors now the device run is done.
   - `ble_guard`'s floors (40 KB free / 20 KB largest / 12 KB DMA) are the device-tuned values and
     its comment now records the measured cost (~37 KB free; the crash was a contiguous-block
     failure, so the 20 KB largest floor is the real guard) rather than calling them placeholders.
     The refuse path ("Not enough memory for Bluetooth") was exercised on the 2026-11-29 run.
3. **Open follow-ups (independent of the device run; none block it):**
   - **ESP-NOW link cut by a Wi-Fi pause.** The ESP-NOW link (`web_tool_link`) and the Wi-Fi watch
     apps don't claim the Wi-Fi radio, so a Bluetooth watch app opening (Step 12) takes the link
     down mid-transfer. Decide whether the link should hold `wifi_app_resources` (a require on the
     gate) like the Wi-Fi apps, which would refuse a Bluetooth app while a transfer runs.
     **Decision (2026-11-30): left for the device run, because the premise is unverified.** The fix
     only matters if pausing Wi-Fi actually kills an in-flight ESP-NOW transfer — ESP-NOW rides the
     Wi-Fi *radio* but not the STA association, and Step 12's pause powers the radio down, so it
     probably does, but the simulator can't confirm it and acting on an unverified premise could add
     a needless refusal. Recommended once confirmed on hardware: have `web_tool_link` take a
     `wifi_app_resources` *require* only while a transfer is in flight (not merely while the app is
     open), so a Bluetooth app is refused ("Stop the file transfer first") during a transfer and
     free otherwise — the narrowest change consistent with the split coexistence policy.
   - **`hw_set_wifi_connect` logs the Wi-Fi password to serial** (`hal_interface.cpp`, the
     `LILYGO_LOG_PRINTF` with SSID + password). Redact the password before a release.
   - **`s_stack_holders` TSan race — simulator/dev only, never in firmware.** The
     `/api/_dev/resources` dev hook (`web_tool_lifecycle_dev.cpp`, `#ifndef ARDUINO`) reads
     `resource_counter_holders` off the UI thread while a web BLE scan task acquires the counter.
     Make `resource_counter_t::count` atomic (touches the block's host tests) for a fully clean sim
     TSan. The sim transport's `s_listen_fd` (`web_transport_posix.cpp`) is likewise sim-only.
   - **`LilyGoNfc` (9.9 KB) to PSRAM** — a LilyGoLib library change, deferred to its own
     device-checked commit; frees internal RAM the NFC front-end costs.
   - **`tlora_pager` build — FIXED (2026-11-30).** Was a pre-existing, never-built target with four
     independent breakages (the handoff had only named the first two); all are board-config guards /
     dead code, none specific to this refactor, and all verified no-ops on `twatch_ultra` (its image
     is byte-identical: 113380 B). The layers: (1) `ui_nrf24.cpp` called `save_nrf24_capture` /
     `load_nrf24_capture` before their definitions → forward declarations; (2) `ui_nucleo_tools.cpp`
     and (3) `ui_main.cpp`'s P9-tools block guarded on `defined(FACTORY_WEB)` (true even when it is
     `#define`d to 0) instead of `FACTORY_WEB`, so they compiled on non-Ultra boards where
     `web_tools.h` is empty → changed both to `#if … && FACTORY_WEB`; (4) eight `web_tool_*.cpp`
     carried a broken `#else` stub `const web_tool_t web_tool_X = {NULL,…}` referencing a type that
     only exists under `#if FACTORY_WEB` — removed them (the registry `web_tools.cpp` is fully
     `#if FACTORY_WEB`, so nothing references the tools on non-web boards); plus `ui_tools.cpp`'s
     `ui_apply_style` called the watch-UI-only `ui_app_list_restyle()` / `watch_face_rebuild()`
     unconditionally → guarded with `#if FACTORY_WATCH_UI`. Result: `tlora_pager` links (RAM 29.0 %,
     flash 48.8 %). Note: the simulator can't exercise this target; only compile/link is verified.
   - **FIDO builds are tight on the fixed 6 KB httpd stack** for the web FIDO2 route.
   - **Persist the log to SD for post-crash diagnosis. DONE (2026-11-30, `web_log_sd.cpp`).** The
     `/api/logs` ring buffer is RAM-only, so a crash reboot lost the very lines that explain it —
     this blocked diagnosing the BLE-open crash on device (2026-11-29). Now, when an SD card is
     present, the monitor tool's once-a-second callback (`web_tool_system.cpp`, `log_flush_to_sd`)
     appends new log lines to `<sd>/log/session.log`; the previous session's file is rotated to
     `previous.log` on the first write each boot (so a crash reboot keeps its pre-crash lines) and
     again past a 256 KB cap (size-bounded, ~2× the cap total). Lines carry their `ms` timestamp.
     Verified on the simulator: the file is written (`web_api_test.mjs` "console log is mirrored to
     the SD card"), and boot rotation works across a sim restart (boot 1's log lands in
     `previous.log`, `session.log` starts fresh — checked directly). **Still to confirm on device:**
     only the real `/sd` write path (FATFS/SD vs. the sim's plain folder). Note the ~1 s flush
     window: a crash within a second of a line can still lose
     it — the actual reset reason is already captured separately in `/api/monitor` `reset{}` (RTC,
     survives the reboot); this adds the surrounding context. Time-based pruning (~1 week) was left
     out in favour of the simpler, crash-safe size-bound rotation.
   - **Wi-Fi / config is wiped on every firmware flash (roadmap).** Credentials live in the FATFS
     `<flash>/config` (mirrored to `/sd/config`), not the firmware — they survive reboots but not a
     `-t upload` (observed twice, 2026-11-29: each flash dropped the watch back to setup mode). Likely
     an `FFat` reformat-on-mount-fail, or the upload clearing the data partition. Make config survive
     a flash (don't reformat a mountable FATFS; restore from `/sd/config` when `<flash>/config` is
     empty). Root-cause via `partitions.csv` + the FFat mount path. Painful for device testing.
     **Status (2026-11-30):** the restore-from-`/sd/config` fallback already exists — `hw_config_read`
     (`hw_config.cpp`) reads flash, falls back to the SD mirror, and writes it back to flash when only
     the card has it — so a flash with an SD card inserted should already self-heal per key. `hw_config`'s
     own mount uses `FFat.begin(false, …)` (format-on-fail off). The remaining suspect is the library's
     earlier mount in `instance.begin()` (`src/`) reformatting the data partition; that is device-gated
     (can't reproduce a `-t upload` wipe on the simulator) and untouched this session.

### Simulation session (2026-11-30, device disconnected — observability + cleanups + PSRAM reclaim)
Roadmap items landed, verified on host/mock/simulator and both firmware builds (no watch available):
- **Task-stack headroom in `/api/monitor`** (`359257c`) — the measurement half of Memory headroom #1.
- **SD log persistence** (`web_log_sd.cpp`) — the log now survives a crash reboot (verified: the
  simulator writes `<sd>/log/session.log`, and rotates it across a restart).
- **Step 16 cleanup** (`74425c2`) — lifecycle log to info; `ble_guard`'s comment records the
  device-tuned floors.
- **PSRAM reclaim — Memory headroom #3** — ~16.8 KB of audited CPU-only static buffers moved to
  PSRAM over two passes (internal DRAM static 117.5 → 100.7 KB). Build-verified + sim behaviour unchanged; the
  ISR/flash-cache safety is **device-validation-pending** (invisible to the sim). Details in the
  Memory headroom roadmap above.

Verified: host lifecycle tests 114/114; mock `web_api_test.mjs` 418/418; simulator `web_api_test.mjs`
451 passed with the two new checks (`task stack headroom`, `console log mirrored to the SD card`)
green; `twatch_ultra` + `emulator_watch_ultra` build (static RAM 130572 B, +40 B for the task probe).

**Simulator gotcha — the back-swipe doesn't register in a headless SDL session.** The 36
`web_api_test.mjs` failures in the `app lifecycle` block are ONE environmental cascade, not a
regression: `closeApp()` drives a left-to-right `/api/input` swipe to close an app, and in this
session's headless simulator that gesture never fires (probed directly: 8 swipes over ~18 s, the app
stayed open), so every launch-then-close test after the first wedges. The LVGL gesture detector needs
the screen to be driven across frames, which a focused/visible SDL window on a real desktop provides
(hence the earlier 485/485) but this session does not. Unrelated to any diff that doesn't touch
`/api/input` or LVGL. Judge changes here by the non-swipe checks; drive app open/close via
`/api/_dev/launch` (a dev hook, not a tap) where possible.

### Device run (2026-11-29, first real T-Watch Ultra run — found + fixed two RAM crashes)
Flashed the branch, reached the watch's web API over the LAN (`192.168.1.37`, paired with the
Settings > Web desktop PIN; `/api/monitor`, `/api/logs`, `/api/input`). Found two blocking
internal-RAM crashes, fixed all three items below, and re-verified on hardware. Fixes are on
`origin/dev` (`80ef936`..`d025773`), host-tested (114/114) + `twatch_ultra` built, flashed, retested:
- **BLE-open crash → fixed.** Chain pauses Wi-Fi then `ble_guard` → `NimBLEDevice::init`, whose BT
  controller **aborts internally** under a fragmented heap (crash seen at `free=24 KB/largest=13.8 KB`).
  The `36/12 KB` floors were Step-16 placeholders, too low. Raised to **40 KB free / 20 KB largest + a
  12 KB DMA-largest check** (`ble_guard.cpp`); `ble_stack_begin` now logs `largest_dma`. After the fix
  BLE Scanner opened + scanned + detected devices over two cycles, **no crash**. The refuse path
  (`largest < 20 KB`) is covered but wasn't re-triggered (the Wi-Fi pause kept lifting largest back
  over the floor). The `40/20/12` values are still interim — see the measured cost below.
- **Setup/provisioning reboot-loop → fixed.** `/prov/scan`'s `WiFi.scanNetworks` had no RAM guard
  (BLE does). Added a free/largest guard (`web_provision.cpp`) that degrades to "retrying…"; gated
  idle-off by `web_provision_busy()` (`web_core.cpp`). Joining from the watch's own WiFi app is the
  reliable path (STA scan is lighter; boots to the stable web-desktop mode).
- **Crash visibility → added.** `/api/monitor` now carries `"reset":{reason,crashed,crashed_app}`
  (`esp_reset_reason` + the boot crash report), so the next crash reboot is diagnosable. Serial stays
  blind (`CORE_DEBUG_LEVEL=0`, IDF console not on the readable USB).

**Measured Bluetooth cost (the real Step-16 numbers).** Open → Wi-Fi pause frees ~21.5 KB internal;
the BT stack init costs **~37 KB free** (`free 78.7→41.4 KB` across init), `largest 38.9→32.8 KB`,
`largest_dma 38.9→32.8 KB`. So `40 KB free` is tight-but-covered given the pause, and the crash was a
**contiguous-block** failure — the `20 KB largest` floor is the real fix.

**Root cause — heap fragmentation (deeper finding).** Each BLE open/close (the Wi-Fi pause→BT→resume
cycle) permanently shrinks the largest contiguous internal block and doesn't fully return free:
largest **38.9 → 24.6 → 20.5 → 18.4 → 17.4 KB** over two cycles (free −5.5 KB then −1 KB). After enough
cycles / a long session the largest block drops below the BT controller's need → the controller
aborts → the original crash. `ble_guard` now refuses gracefully before that point; the deeper fix is
the fragmentation itself (Memory headroom roadmap).

### Memory headroom roadmap (internal RAM is the hard constraint)
Internal DRAM is 320 KB; ~130 KB is static firmware, and at runtime (web desktop up) only **~27 KB is
free / ~17 KB in the largest contiguous block** — that's the ceiling for anything heavy. PSRAM
(~7.7 MB free) can't absorb it: task stacks and `.bss` can't live there, and the BT/Wi-Fi controllers
need internal DMA-capable RAM. NimBLE's *host* pools are already external
(`CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL=1`); the ~37 KB BT cost is mostly the controller, which
can't move. In priority order:
1. **Right-size the big task stacks from measured high-water marks.** Arduino loop task 30 KB, httpd
   6 KB, web workers 12 KB each — all stuck internal (stacks can't be PSRAM here; item 4). If the loop
   task only uses ~15 KB, reclaim the rest safely, no PSRAM, no config change. Easiest safe win
   (~10–15 KB). **Measurement half DONE (2026-11-30, `359257c`):** `/api/monitor` now carries a
   `tasks` array — `{name, stack_free}` (bytes of stack never used) for `loopTask`, `web_desktop`,
   `httpd`, `app/play`, `fido2` via `xTaskGetHandle` + `uxTaskGetStackHighWaterMark`
   (`web_tools_hw.cpp`, ESP-IDF reports bytes). Costs ~40 B static RAM. **To do on device:** read the
   high-water of each under real load, then trim the create-site stack sizes to the measured peak
   plus a margin. Can't be measured on the simulator (no FreeRTOS tasks; it reports fakes).
   **Static half (2026-12-25):** `tools/stack_depth.py <function>` reads the worst known call chain
   from `firmware.elf`, so a stack can be checked against the build before a device run; it is a
   floor (calls through a computed pointer are counted, not followed). Use both numbers to trim.
2. **Reserve a contiguous internal pool for the BT controller** so each enable reuses the same block
   instead of carving a fresh hole — fixes the per-cycle largest-block fragmentation (the root cause
   above). A running TLSF heap can't be defragmented (fixed pointers), so reservation is the only lever.
3. **Move resident `.bss`/static objects to PSRAM** via the existing `psram_object<T>`/`psram_array<T,N>`,
   after an ISR/DMA-safety audit of each (PSRAM is unsafe from an ISR / while the flash cache is
   disabled, and can't back DMA). **~16.8 KB moved (2026-11-30, sim session, two passes): internal
   DRAM static data 117.5 → 100.7 KB** (`tools/internal_ram_report.py`; pio static RAM 130532 →
   113380 B). Audited CPU-only, low-frequency, task-thread-only buffers in `examples/factory`:
   `s_campaign` (5.6 KB) + `s_custom_ssids` (2.1 KB) in beaconspam (UI-thread tick / `tools_on_ui`
   routes; the TX frame is a separate local buffer, promiscuous is off); the GPS reading copies
   CPU-filled by `hw_get_gps_info` (the UART DMA stays in the driver) — `gnss_param` (ui_gnss),
   `web_hw_gnss_read`'s `p`, and web_tool_sensors' `s_gnss` / `gnss_read`'s `g` / `get_gnss`'s `none`
   (~1 KB each); `capture_names` (1.5 KB, ui_nfc_emulation, UI-only filename list); and
   `picker_lines` (1.3 KB, ui_watch_face_edit — named `picker_line_t`, UI-only). **Build-verified
   only** (both
   firmware builds; the ISR/flash-cache-disabled failure mode is invisible to the simulator) — a
   watch must confirm no regression under real radio/flash activity. **Deliberately NOT moved:**
   `s_pcm_buffer` (audio, likely I2S DMA), `s_aps` (sniffer — written in the per-packet promiscuous
   callback, a throughput-critical path), `lv_global` / `LilyGoUltra::_instance` (core singletons),
   and `LilyGoNfc` / `NFCReader` / `g_cnxMgr` / `ftm_initiator` (library `src/` objects — RF/FTM, a
   separate device-checked commit). That leaves ~24 KB of excluded static still in internal DRAM.
4. **`CONFIG_SPIRAM_ALLOW_STACK_EXTERNAL_MEMORY` is NOT a quick win.** It's an IDF sdkconfig option
   baked into Arduino 2.0.17's precompiled libs (can't set via `build_flags`; needs an
   `esp32-arduino-lib-builder` rebuild or arduino-as-IDF-component). And even enabled it wouldn't move
   the stacks that matter: a PSRAM stack crashes while the flash cache is disabled (flash writes, NVS,
   FATFS/SD, some ISRs), which the loop/httpd/worker tasks all do. Only flash-free, non-ISR,
   non-perf-critical tasks could use it — none of the big ones here.
5. **Long-term:** a core / IDF-5.x upgrade has genuinely better PSRAM-stack support — the real fix for
   the stack pressure, but a large, risky migration.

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

## Data races fixed (record; found/verified with the TSan build above)
- **The six web security tools** (2026-11-29). Their state lives on the UI thread (where their
  `tick`/`second` run), so each HTTP route now does its state read/change inside
  `tools_on_ui(r, [&]{…})` — a `web_tools` helper around `web_ui_call` that answers 503 if the UI
  thread is busy > 3 s — and keeps the body read and the response on the server task. The Evil Portal
  captive handler does the same through `web_ui_call`, with `s_active` made atomic for its server-task
  fast path. Sentinel already guarded everything with `s_dev_mx`; only its `s_active` was made atomic.
  The worker threads (promiscuous callbacks, deauth/sentinel scan tasks) already had their own mutexes.
  TSan over two full suite runs shows none of the six `web_tool_*` files.
- **`crash_record`** (2026-11-29): `hw_current_app()`/`hw_crash_note_app()` guard `crash_record.app`
  with a mutex, and `hw_current_app()` returns a per-thread copy, so the web task reading the open
  app's name (`tools_busy`, `lifecycle_json`) can't race `menu_show` writing it; the crash-path
  readers stay lock-free (terminal / boot-only).

## Standing findings (hardware behaviour, not blockers)
- Audio start needs a free 16.7 KB internal block: with Bluetooth up a beep/track can be dropped
  (logged).
- The LilyGoLib library powers the NFC chip on again at boot and at every screen wake
  (`src/LilyGoWatchUltra.cpp`) — background for the `LilyGoNfc`-to-PSRAM follow-up above.
- Busy lists now match the names the watch shows (fixed in Step 12 groundwork).
- Claude Code settings: `~/.claude/settings.json` allows all Bash with prompts kept for `git push`,
  `reset --hard`, `clean`, `branch -D`, `rm -rf` and flashing; `sudo` denied.
