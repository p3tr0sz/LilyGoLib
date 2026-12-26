# App resource lifecycle — step-by-step refactor plan

> Paths are those of the time it was written. `lifecycle/` is now in `core/lifecycle/` and `services/`, its
> tests are in the `tests/` folders there.

Goal: heavy apps (Bluetooth, Wi-Fi tools, NFC, audio, …) **acquire their resources when they
open and release them when they close**, like NucleoOS on the Cardputer. Light apps (Timer,
Calculator, Compass, …) are unchanged. The point is internal RAM: the ESP32-S3's Bluetooth
controller and Wi-Fi need it, there is ~40 KB free at runtime, and the BLE controller asserts
(watchdog reboot) instead of failing when it runs short.

Research notes with verified file:line references (launcher, app→resource table, RAM
consumers): [`app-lifecycle-design.md`](app-lifecycle-design.md) — use it to tick off Step 0.
Where the two disagree, the design notes' code references win; this plan's step order stands.

### Corrections from the research (override the steps below)
- **No launcher exit hook exists.** The launcher never calls `exit_func_cb` on a normal close
  (only on the crash-during-setup path, `ui_main.cpp:755`). Every app's back handler does its
  own cleanup and then calls `menu_show()` (`ui_main.cpp:630`). So in Step 5: **acquire the lease
  in `ui_launch_app`, release it in `menu_show()`** — not around `setup_func_cb`/`exit_func_cb`.
  The new `app_t` field is named `needs` in the design notes; pick one name and use it everywhere.
- **Never pause Wi-Fi with `web_server_stop()`.** It also stops the web tools timer
  (`web_core.cpp:1291`), which runs the automation rule engine; the web monitor would start the
  fallback AP and the idle-off timer would treat the pause as idle. Step 12 must add
  `web_server_link_down()` / `web_server_link_up()` that drop only the network link (see the
  design notes' "Wi-Fi gate": soft want / hard require / hush as separate functions).
- **Nobody owns Wi-Fi today — and the driver is OFF after boot** (corrected by the Wi-Fi track):
  `factory.ino:137-139` is `WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(false); WiFi.disconnect(true)`,
  and `disconnect(true)` deinits the driver. It comes up on demand: the rejoin of a saved network
  (`hw_wifi_autoconnect`), a scan, the fallback access point, provisioning, the security tools —
  and once up nothing turned it off; the quick-settings "off" only leaves the network.
- **BLE HID never stops Bluetooth**: `ble_stack_end` skips while a GATT server exists
  (`ble_guard.cpp:53`), and its async start task races with stop (`ble_hid_helper.cpp:456,478`).
  Step 8 must delete the server and join the start task before release.
- **Coexistence — decided (user, 2026-11-29): the split policy, (b).** Only the web desktop's own
  BLE tools (BLE Scan window, Sentinel from the browser) need both radios at once. So: Wi-Fi
  *always* yields while a **watch app** holds Bluetooth (driver and web link down, automation keeps
  running, back on close; frees Wi-Fi buffers before the BT controller allocates, so it can't fail
  later under Wi-Fi traffic; Bluetooth refused while a web Wi-Fi tool runs), and the **web BLE
  tools** keep both radios behind the existing memory check. Steps 11–13 follow the design notes'
  stages 6–9 (`resource_gate`, `web_server_link_down/up`, `wifi_yields_to_bluetooth`), not the
  RAM-gated `radio_coexistence` below. (Rejected: (a) pause Wi-Fi only when RAM is short.)
- **Step 1 first**: the design notes start with measurement (internal-RAM logging,
  `/api/monitor` free/largest-block fields, `internal_ram_report.py`) and simulator routes
  `/api/_dev/resources`, `/api/_dev/launch`, `/api/_dev/refuse` for integration tests — fold these
  into Steps 0–1 and 5–6.

### Names (decided in Step 0; the design notes' blocks, with readable names)
The code follows the design notes' model — a resource is `{ name, acquire, release, context }` and
bigger resources are composed from ready-made acquire/release pairs — under these names:

| Design notes | Code | File |
|---|---|---|
| `resource_t`, `res_why_t` | `app_resource_t`, `resource_error_t { char message[80]; }` | `lifecycle/app_resource.h` |
| `res_counted`, `res_count_t` | `resource_counter_acquire/release`, `resource_counter_t` | `lifecycle/resource_counter.{h,cpp}` |
| `res_chain` | `resource_chain_acquire/release` (+ `_list` forms) | `lifecycle/resource_chain.{h,cpp}` |
| `app_lease` | `app_lease_t` + `app_lease_acquire/release`; the launcher's one lease: `open_app_lease_take/return` | `lifecycle/app_lease.{h,cpp}`, `lifecycle/open_app_lease.{h,cpp}` |
| `app_t.needs` | `app_t.resources` | `ui_define.h` |
| `res_gate`, `coex_wifi_yields`, `worker_state` | `resource_gate`, `wifi_yields_to_bluetooth`, `worker_state` | `lifecycle/…` |
| `res_bluetooth.cpp`, `res_nfc.cpp`, `res_sim.cpp` | `lifecycle/resources/<name>_resource.cpp`, simulator halves in `<name>_sim.cpp` | `lifecycle/resources/` |

Branch: work on a branch off `dev` (`refactor/app-lifecycle`), one commit per step,
firmware building and working after every step.

Status: Steps 0–10, 12–15, the Wi-Fi gate groundwork and `ui_job_queue` done (2026-11-29); next steps and the
device checklist: [`app-lifecycle-handoff.md`](app-lifecycle-handoff.md). Baseline: simulator `web_api_test.mjs` 419/419.

---

## 0. Ground rules (user's requirements — non-negotiable)

- **Small files, composition.** Each building block is its own small file with a one-line
  purpose. Compose blocks (structs of function pointers, small modules) — no inheritance trees,
  no god-modules. Don't grow `ui_main.cpp` / `hal_interface.cpp`; add new files.
- **No behaviour-switching booleans.** No `foo(x, bool fast)` / `bool is_wifi_app` that changes
  what a function does wholesale. Use two functions, or compose a different block.
  (A `bool` *result* — "did it succeed" — is fine.)
- **Readable names.** Name things for what they are: `bluetooth_resource`, `app_lease_acquire`,
  not `res_mgr2`, `do_stuff`.
- **Automated tests for every pure-logic block** (host C++ tests, no ESP-IDF/LVGL), plus the
  existing web API suite on the simulator for integration.
- **Small steps, no regressions.** Each step is independently buildable, testable and
  committable. If a step grows, split it.
- Commits: one line, conventional prefix (`feat(lifecycle): …`), no Co-Authored-By trailer.

---

## 1. Current state (what we know)

### Memory
- Internal RAM free at runtime: **~40 KB** (was 28 KB before commit `9f4e81f`).
- Static internal DRAM: 130 KB (was 194 KB) after `psram_static.h` moved ~64 KB of app buffers
  to PSRAM. Arduino core 2.0.17 / ESP-IDF 4.4: **task stacks cannot live in PSRAM**
  (`CONFIG_SPIRAM_ALLOW_STACK_EXTERNAL_MEMORY` off), `.bss` cannot be put in PSRAM by attribute.
- `malloc` > 4096 B goes to PSRAM automatically (`CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=4096`);
  Wi-Fi/LwIP buffers already try PSRAM (`CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y`).

Biggest remaining internal-RAM users (sizes from `xtensa-esp32s3-elf-nm -S --size-sort -C
firmware.elf`, DRAM range 0x3FC88000–0x3FD00000, plus task stacks):

| Consumer | Size | Where | Always resident? |
|---|---|---|---|
| Arduino loop task stack | 30 KB | `hal_interface.cpp:910` `getArduinoLoopTaskStackSize()` | yes |
| Audio player task stack | 16 KB | `hal_interface.cpp:2381` `xTaskCreate(playerTask, "app/play", 16 KB)` | yes, idle until music plays |
| httpd task stack | 6 KB, 4 sockets (fixed since Step 15; the 12 KB branch ran only when the server started with the radio off) | `web_transport_esp.cpp` | while web server runs |
| Web desktop worker tasks | 12 KB each | `web_transport_esp.cpp:585` `web_plat_spawn` | per request, transient |
| `LilyGoNfc` object | 9.9 KB | `src/nfc/LilyGoNfcService.h:541` | yes |
| `lv_global` | 4.7 KB | LVGL | yes (keep) |
| `g_cnxMgr` | 3.8 KB | Wi-Fi connection manager | yes |
| `ftm_initiator` | 2.8 KB | Wi-Fi FTM tool | yes |
| `NFCReader` | 2.0 KB | NFC | yes |
| `s_custom_ssids`, `s_pcm_buffer` | 2 KB each | beacon spam, audio | yes |
| BT controller + NimBLE host task | ~30–40 KB, not measured yet (needs the watch on USB; the `ble: start …` / `ble: started …` lines in `ble_guard.cpp` give it) | `ble_guard.cpp` | while BLE runs |
| `fido2` task stack | 10 KB | `fido2_device.cpp:133` | FIDO builds only |

### What exists already (building blocks to reuse)
- `ble_guard.{h,cpp}`: `ble_stack_begin(name, why, len)` checks internal RAM (36 KB free /
  12 KB contiguous) before `NimBLEDevice::init`, `ble_stack_end()` deinits unless a GATT server
  runs. Used by `ui_ble_scanner.cpp`, `ble_hid_helper.cpp`, `ui_paw_mouse.cpp`,
  `web_tools_hw.cpp`. BLE Scanner calls `ble_stack_end()` in `cleanup()`.
- `psram_static.h`: `psram_array<T, N>()` / `psram_object<T>()` — static storage in PSRAM.
- `CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL=1` in `LilyGoLib-PlatformIO/platformio.ini`
  (`[env:twatch_ultra]`): NimBLE host pools in PSRAM.

### App model today (verified in Step 0)
- `app_t { app_func_t setup_func_cb; app_func_t exit_func_cb; void *user_data; }` —
  `ui_define.h:260-264`. Initialisers are designated (`{ .setup_func_cb = … }`) or positional
  `{ NULL, NULL, NULL }` (`ui_nucleo_tools.cpp:972`); a new last field stays NULL in both.
- `register_app(name, icon, app_t *)` — `ui_main.cpp:1242`, fills `app_registry[]`.
- **Open — one place.** `ui_launch_app` (`ui_main.cpp:732`) is the only caller of
  `setup_func_cb`. Every watch launch reaches it through `watch_shell_launch`
  (`ui_watch_shell.cpp:213`): the app list (`ui_app_list.cpp:189`), face slots
  (`ui_watch_face.cpp:109`), quick settings (`ui_quick_settings.cpp:183`), the face editor
  (`ui_watch_face_edit.cpp:331`) and the simulator's `FACTORY_SIM_APP` (`ui_main.cpp:2565`). The
  grid UI of the other boards calls it from `grid_icon_click_cb` (`ui_main.cpp:771`).
- **Close — one place.** The launcher calls `exit_func_cb` only when setup throws
  (`ui_main.cpp:755`). On a normal close (back button or edge swipe) the app's own back handler
  runs its cleanup and then `menu_show()` (`ui_main.cpp:634`), which calls
  `watch_shell_on_app_exit()` (`ui_watch_shell.cpp:227`). The throw path also ends in
  `menu_show()`. So the lease is taken in `ui_launch_app` and returned in `menu_show()`.
- **Other paths.** Screen off / light sleep keep the app open (no exit; `hw_sleep` only deletes the
  audio task, `hal_interface.cpp:4135`). Switching apps can't happen while one is open
  (`watch_shell_launch` returns while `view == WATCH_VIEW_APP`). A crash reboots the watch.

### App → resource table (verified in Step 0)
| App(s) | Resource | Starts | Stops on exit? |
|---|---|---|---|
| BLE Scan | NimBLE | `ble_stack_begin` at the first scan (`ui_ble_scanner.cpp:538`) | yes — `ble_stack_end` in `cleanup()` (`:1104`) |
| BLE HID | NimBLE + GATT server, 6 KB start task | `startAsync` task (`ble_hid_helper.cpp:456`) → `ble_stack_begin` (`:91`) | **no** — `stop()` (`:478`) ends advertising only; `ble_stack_end` skips while a server exists (`ble_guard.cpp:53`); the start task races with `stop()` |
| PAW Mouse | NimBLE + GATT server | — | not registered (`ui_main.cpp:2306` commented out) |
| Sentinel (watch + web) | NimBLE, a passive scan every few seconds | `web_hw_ble_scan` from a spawned task (`web_tool_sentinel.cpp:134`) | each scan inits and deinits the stack itself (`web_tools_hw.cpp:695,719`) |
| Web BLE scan | NimBLE | `web_tools_hw.cpp:695` (spawned task, not the UI thread) | deinit when it started the stack (`:719`) |
| WiFi Sniffer, Airspace, Presence, Evil Portal, Deauth Flood, Beacon Spam | Wi-Fi promiscuous / AP / ESP-NOW | `tools_wifi_claim` (exclusive owner, `web_tools.cpp:135`) | each tool's stop restores STA and calls `tools_wifi_release` |
| WiFi, WiFi Analyzer, WiFi Tools, Wardrive | Wi-Fi STA scan/join | the driver is always on | — |
| Walkie | Wi-Fi + ESP-NOW + I2S + 2 tasks | `ui_walkie.cpp:282,312` | tasks deleted on exit |
| NFC, NFC Card (+ web NFC) | ST25R3916 power + `LilyGoNfc` service | `hw_start_nfc_discovery/emulation` (`hal_interface.cpp:2274,2285`) | yes — `hw_stop_nfc` powers it off (`:2299`; `ui_nfc.cpp:555`, `ui_nfc_emulation.cpp:545`) |
| Player, Net Radio, web audio, beeps (GNSS, LED, Presence), boot sound | `app/play` task, 16 KB | created at boot (`hal_interface.cpp:2381`); queue senders `hal_interface.cpp:3821-3990` | never (only `hw_sleep`) |
| Recorder, Mic, I2S Test, Music Eyes | I2S in + own task | per app | per app |
| FIDO2 Key | `fido2` task, 10 KB (`fido2_device.cpp:133`) | at boot in FIDO builds | never; no Bluetooth |
| Timer, Stopwatch, Calculator, Compass, Settings, … | — | — | light — no change |
| Web desktop (always on) | Wi-Fi STA (+ fallback AP), httpd | `factory.ino:137,181,183` | never — nobody owns Wi-Fi |

---

## 2. Target design

```
app_t ──declares──▶ resources[] (NULL-terminated list of const app_resource_t*)
launcher ─open──▶ app_lease_acquire(lease, resources) ─ok──▶ setup_func_cb
                                                     └fail─▶ resource_notice_show(why)  (app not opened)
launcher ─close─▶ exit_func_cb ──▶ app_lease_release(lease)
web tool ──────▶ resource_scope (acquire on entry, release on exit) — same resources
```

### Building blocks (one small file each)
| File | Purpose | Host-testable |
|---|---|---|
| `lifecycle/app_resource.h` | `app_resource_t { const char *name; bool (*acquire)(resource_error_t *); void (*release)(void); }` + `resource_error_t { char message[64]; }` | header only |
| `lifecycle/resource_counter.{h,cpp}` | Reference-counts one resource: first user acquires, last user releases | ✔ |
| `lifecycle/app_lease.{h,cpp}` | Acquires a list in order; on failure rolls back what it got (reverse order); releases in reverse order; release twice is a no-op | ✔ |
| `lifecycle/resource_scope.h` | C++ RAII wrapper around a lease, for web tools / non-app code | ✔ |
| `lifecycle/memory_probe.{h,cpp}` | `internal_ram_t { size_t free; size_t largest; }` read through an injectable function pointer | ✔ (fake probe) |
| `lifecycle/radio_coexistence.{h,cpp}` | Pure decision: given BT need, Wi-Fi state and free RAM → `COEX_PROCEED` / `COEX_PAUSE_WIFI_FIRST` / `COEX_REFUSE` | ✔ |
| `lifecycle/resources/bluetooth_resource.cpp` | Wraps `ble_stack_begin`/`ble_stack_end` | device/sim |
| `lifecycle/resources/wifi_pause_resource.cpp` | Pauses Wi-Fi + web desktop, resumes on release | device/sim |
| `lifecycle/resources/wifi_radio_resource.cpp` | Wi-Fi tool apps: radio ready on acquire, web-desktop mode restored on release | device/sim |
| `lifecycle/resources/nfc_resource.cpp` | NFC front-end powered/initialised only while held | device/sim |
| `lifecycle/resources/audio_player_resource.cpp` | Creates the 16 KB player task on acquire, deletes it on release | device/sim |
| `lifecycle/app_resource_sets.cpp` | Named lists composed from the resources: `bluetooth_app_resources[]`, `wifi_tool_resources[]`, `nfc_app_resources[]`, `audio_app_resources[]` | — |
| `lifecycle/ui_resource_notice.cpp` | Shows "Not enough memory for Bluetooth (N KB free)" etc. when an app can't open | sim |

Notes on the "no bool flags" rule:
- Light vs heavy is **not** a flag: a light app simply has `resources = NULL`.
- "Bluetooth but pause Wi-Fi if needed" is **composition**: a resource set
  `{ &wifi_pause_when_short, &bluetooth_resource, NULL }`, not `bluetooth_acquire(bool pause_wifi)`.
- Hardware calls are injected as function pointers into the pure blocks, so tests use fakes.

`app_t` becomes:
```c
typedef struct {
    app_func_t setup_func_cb;
    app_func_t exit_func_cb;
    void *user_data;
    const app_resource_t *const *resources;   /* NULL-terminated; NULL = light app */
} app_t;
```
(Designated initialisers already used — `{.setup_func_cb = …}` — so existing apps compile
unchanged with `resources` = NULL.)

### Wi-Fi / Bluetooth coexistence decision
Both may not fit in internal RAM at once. Options:
1. **Refuse** Bluetooth with a message when RAM is short (today's behaviour, safe, annoying).
2. **Pause Wi-Fi only when RAM is actually short** while a Bluetooth app is open; the web desktop
   goes offline with a notice on the watch ("Wi-Fi paused while Bluetooth is on"); resume on exit.
3. Always pause Wi-Fi for Bluetooth apps (simplest, but needlessly drops the web desktop).

**Recommended: 2**, implemented as `radio_coexistence` (pure decision, tested) +
`wifi_pause_resource` (mechanism). Falls back to 1 if pausing Wi-Fi still doesn't free enough.
Confirm with the user before Step 11 ships.

---

## 3. Steps

Each step: one commit, firmware builds for `twatch_ultra` **and** `emulator_watch_ultra`,
host tests pass, nothing visibly changes unless the step says so.

Common commands (from `LilyGoLib-PlatformIO`, sibling of `LilyGoLib`):
- Device build: `pio run -e twatch_ultra`
- Simulator build: `pio run -e emulator_watch_ultra` (⚠ building a *different* env in the same
  PlatformIO project wipes `.pio/build` when another build runs — never build two envs at once,
  and never while another session builds there; a git worktree with its own sibling
  `LilyGoLib-PlatformIO` worktree avoids it)
- Flash: `pio run -e twatch_ultra -t nobuild -t upload` (if "No serial data received": put the
  watch in download mode — hold BOOT, press reset)
- Host tests: `examples/factory/tools/run_lifecycle_host_test.sh`
- Sim API suite: see `docs/testing-coverage-map.md` / memory "web-testing-gotchas"
- Serial log: `ESP_LOGE` lines are visible on the USB console, `ESP_LOGW`/`Serial.printf` are
  not (log level). Capture with the PlatformIO python:
  `/usr/local/Cellar/platformio/*/libexec/bin/python3 -c "import serial…"` (pyserial).

### Step 0 — Verify inventory (doc only)
- Goal: replace every "Step 0" / "?" in section 1 with facts.
- Checklist (done — facts in section 1 and in the design notes):
  - [x] The single launcher function(s) that call `setup_func_cb` / `exit_func_cb` (file:line);
        whether exit runs on every path (back button, edge swipe, sleep, app switch, crash recovery).
  - [x] For each heavy app: which resources it starts, and whether it stops them on exit.
  - [x] BLE HID / PAW Mouse: do they delete their GATT server on exit? (`ble_stack_end` skips
        deinit while `NimBLEDevice::getServer()` is non-NULL.) — BLE HID: no; PAW Mouse is not
        registered.
  - [x] Wi-Fi ownership: who starts STA/AP at boot (web desktop, provisioning, fallback AP in
        `web_transport_esp.cpp`), how Wi-Fi tool apps change the mode, who restores it.
  - [x] NFC: what `LilyGoNfc` (9.9 KB) holds, whether the ST25R3916 is powered down on exit — yes.
  - [x] Audio: every caller that queues to `playerQueue` (`hal_interface.cpp`) — apps, the web
        audio tool, beeps and the boot sound, so the task must come up on demand, not per app.
  - [ ] Measure BT cost: flash current `dev`, open BLE Scanner, read the `ble: start …` /
        `ble: started …` lines → real internal-RAM cost of the BT stack. **Pending**: no watch on
        USB during Step 0. Step 1's launch/close RAM log records it on the next device run.
- Commit: `docs(lifecycle): verified app→resource inventory and BT memory cost`

### Step 1 — Host test harness
- Goal: a tiny, dependency-free C++ test runner for lifecycle blocks.
- Files: `tools/host_test.h` (≈40 lines: `TEST(name)`, `EXPECT_EQ`, `EXPECT_TRUE`, summary,
  non-zero exit on failure), `tools/lifecycle_host_test.cpp` (one trivial test),
  `tools/run_lifecycle_host_test.sh` (modelled on `run_fido2_host_test.sh`: `c++ -std=c++17
  -Wall -Werror -I examples/factory …`).
- Tests: `harness_reports_failure` (a deliberately failing check makes the binary exit non-zero —
  run as a sub-check in the script).
- Commit: `test(lifecycle): host test harness for lifecycle building blocks`

### Step 1b — Measurement (from the design notes' stage 1)
- `lifecycle/memory_probe.h` (`internal_ram_now()`), `lifecycle/lifecycle_log.h`, implemented per
  platform in `lifecycle/lifecycle_platform_{esp,sim}.cpp`; the host tests link a fake
  (`tools/lifecycle_test_platform.cpp`). `lifecycle/ram_watch.{h,cpp}` logs internal RAM when an
  app opens (`ui_launch_app`) and closes (`menu_show`), with the change since open — on serial and
  in the web desktop's `GET /api/logs`, so the BT cost can be read without USB.
- `/api/monitor` `mem.heap_internal_free` / `mem.heap_internal_largest` (sim, mock, docs, test).
- `tools/internal_ram_report.py`: static symbols ≥ 1 KB in internal DRAM, largest first.
- Commit: `feat(lifecycle): log internal RAM at app open and close, report it in /api/monitor`

### Step 2 — `app_resource.h` + `resource_counter`
- Goal: the resource descriptor and a reference counter.
- Files: `lifecycle/app_resource.h`, `lifecycle/resource_counter.{h,cpp}`:
  ```c
  typedef struct { const app_resource_t *resource; uint8_t users; } resource_counter_t;
  bool resource_counter_acquire(resource_counter_t *, resource_error_t *);
  void resource_counter_release(resource_counter_t *);
  ```
- Tests: `first_acquire_calls_resource`, `second_acquire_only_counts`,
  `last_release_calls_release`, `failed_acquire_leaves_count_zero`,
  `release_without_acquire_is_noop`.
- Commit: `feat(lifecycle): app_resource descriptor and reference-counted holder`

### Step 3 — `app_lease`
- Goal: acquire a NULL-terminated resource list atomically.
- Files: `lifecycle/app_lease.{h,cpp}`:
  ```c
  typedef struct { const app_resource_t *const *held; uint8_t count; } app_lease_t;
  bool app_lease_acquire(app_lease_t *, const app_resource_t *const *resources, resource_error_t *);
  void app_lease_release(app_lease_t *);
  ```
  Uses a small static table of `resource_counter_t` keyed by resource pointer
  (`lifecycle/resource_counters.cpp`), so two leases sharing Bluetooth count correctly.
- Tests: `acquires_in_order`, `rolls_back_in_reverse_on_failure`, `releases_in_reverse_order`,
  `null_list_is_light_app`, `double_release_is_noop`, `two_leases_share_one_acquire`,
  `error_message_names_failing_resource`.
- Commit: `feat(lifecycle): app_lease acquires a resource list with rollback`

### Step 4 — `resource_scope` (C++ RAII)
- Goal: non-app code (web tools) holds resources for a scope.
- File: `lifecycle/resource_scope.h` — `class ResourceScope { explicit ResourceScope(const
  app_resource_t *const *); bool ok() const; const char *error() const; ~ResourceScope(); }`.
- Tests: `scope_releases_on_destruction`, `failed_scope_releases_nothing`.
- Commit: `feat(lifecycle): ResourceScope for web tools`

### Step 5 — `app_t.resources` + launcher hook (no app migrated yet)
- Goal: the launcher acquires/releases a lease around every app; all apps still have
  `resources = NULL`, so behaviour is identical.
- Files: `ui_define.h` (add field), new `lifecycle/app_launch.{h,cpp}`:
  ```c
  bool app_launch_open(const ui_app_entry_t *, lv_obj_t *parent);   /* lease, then setup */
  void app_launch_close(const ui_app_entry_t *, lv_obj_t *parent);  /* exit, then release */
  ```
  Replace the direct `setup_func_cb` / `exit_func_cb` calls found in Step 0 with these.
- Tests: host — none new (logic is in the lease); sim — `web_api_test.mjs` full run; launch and
  close 5 apps via `/api/input` and screenshot.
- Manual: open/close Timer, Settings, NFC, BLE Scanner on the watch.
- Commit: `refactor(lifecycle): launcher opens and closes apps through app_launch`
- Done as: `lifecycle/open_app_lease.{h,cpp}` (the launcher's one lease) taken in `ui_launch_app`
  (now `bool`: false = refused, nothing changed; `watch_shell_launch` then keeps its view) and
  returned in `menu_show()`, then the RAM log. Sim hooks in `web_tool_lifecycle_dev.cpp`:
  `GET /api/_dev/resources` → `{app, held}`, `POST /api/_dev/launch {name}`; back is the
  `/api/input` swipe after the open slide. `web_api_test.mjs` "app lifecycle" section.

### Step 6 — `ui_resource_notice`
- Goal: when a lease fails, show the reason and don't open the app.
- File: `lifecycle/ui_resource_notice.{h,cpp}` — `void ui_resource_notice_show(const char *message)`
  (a short toast/sheet using existing ui_tools styles).
- Verify on sim with a test-only resource that always fails (registered only in the emulator
  build, e.g. under `#ifndef ARDUINO`, as its own file `lifecycle/resources/failing_resource_sim.cpp`).
- Commit: `feat(lifecycle): show why an app could not open`
- Done as: `lifecycle/platform/ui_resource_notice.{h,cpp}` ("Can't open <app>" + the reason,
  failure haptic), `lifecycle/refusal_switch.{h,cpp}` (pure: the next acquire of a named resource
  fails) behind `POST /api/_dev/refuse {resource}`; the simulator half of every concrete resource
  asks it first. `GET /api/_dev/resources` also reports `holders` of the counted resources listed
  in `web_tool_lifecycle_dev.cpp`. End-to-end refusal test lands with the first resource (Step 7).
- Layout from here: pure blocks directly in `lifecycle/` (the host test globs them), platform/UI
  halves in `lifecycle/platform/`, concrete resources in `lifecycle/resources/` (`<name>_resource.h`
  exports the resource and its app list; `_esp.cpp` / `_sim.cpp` halves).

### Step 7 — Bluetooth resource; migrate BLE Scanner
- Goal: first real resource.
- Files: `lifecycle/resources/bluetooth_resource.{h,cpp}` (acquire → `ble_stack_begin`, release →
  `ble_stack_end`), `lifecycle/app_resource_sets.{h,cpp}` with `bluetooth_app_resources[]`.
  `ui_ble_scanner.cpp`: declare `.resources = bluetooth_app_resources`; remove its own
  `ble_stack_end()` from `cleanup()` and `ensure_ble_stack()` init (stack already up).
- Tests: host — bluetooth_resource with injected begin/end fakes: `acquire_calls_begin`,
  `begin_failure_returns_message`.
- Manual: BLE Scanner opens and lists devices; serial shows `ble: started` on open and
  `ble: stopped` on close; reopen works.
- Commit: `feat(lifecycle): BLE Scanner holds Bluetooth through its lease`
- Done as: `lifecycle/resources/bluetooth_resource.{h,cpp}` — `bluetooth_stack_resource` (counted,
  over `bluetooth_stack_hardware`: `bluetooth_stack_esp.cpp` → ble_guard on the watch,
  `bluetooth_stack_sim.cpp` in the simulator, which honours the refusal switch),
  `bluetooth_resource` (a chain, so the Wi-Fi-yields part slots in front later) and
  `bluetooth_app_resources`. One Bluetooth name for the stack, `bluetooth_device_name()`
  (`bluetooth_name.cpp`: "T-Watch-Ultra-XXXXXX", what BLE HID advertises). BLE Scanner declares
  it; its own `ble_stack_begin/end` are gone (scan checks the stack is up). Sim test: BLE Scanner
  holds Bluetooth while open, gives it back on close; refused → not opened, logged, next tap works.

### Step 8 — Migrate BLE HID and PAW Mouse
- Goal: same for GATT-server apps; their exit deletes the server so release can deinit.
- Files: `ble_hid_helper.cpp`, `ui_paw_mouse.cpp` (+ whatever Step 0 found), app registrations.
- Manual: pair as keyboard, close app, BLE Scanner still opens afterwards (stack was released).
- Commit: `feat(lifecycle): BLE HID and PAW Mouse release Bluetooth on exit`
- Done as: BLE HID declares `bluetooth_app_resources`; the lease starts the stack synchronously, so
  `ble_hid_helper` lost its 6 KB start task, its timed wait and the STARTING/TIMEOUT states
  (`start()` / `stop()` on the UI thread). `ble_stack_end` no longer skips while a GATT server
  exists — the counter decides now — and `deinit(true)` deletes the server with the stack; HID keeps
  its GATT objects only within one stack generation (`ble_stack_generation()`) and rebuilds them
  after a deinit. HID advertises `bluetooth_device_name()` (same name as before). BLE HID is
  compiled out on boards with neither keyboard nor trackball — the Ultra and its simulator — so it
  was compile-checked on `tlora_pager` (its objects build; that env's link fails in
  `ui_nucleo_tools.cpp` / `ui_nrf24.cpp`, pre-existing and untouched here). PAW Mouse is not
  registered (`ui_main.cpp`), left as is.

### Step 9 — Web BLE scan through `ResourceScope`
- Goal: `web_hw_ble_scan` (`web_tools_hw.cpp`) uses `ResourceScope` instead of its own
  init/deinit pair.
- Tests: sim `web_api_test.mjs` BLE scan route.
- Commit: `refactor(lifecycle): web BLE scan uses ResourceScope`
- Done as: the Bluetooth stack is `locked(counted(hardware))` — new pure `lifecycle/locked_resource`
  (inner runs inside an injected lock; host test races 8 threads) — because web scans run in their
  own tasks and, with the web server off, nothing would serve a `web_ui_run` hand-off (and
  `web_plat_spawn` runs the job inline on the UI thread when it can't make a task). So
  `web_hw_ble_scan` (watch and simulator) holds `bluetooth_web_tool_resources` (the stack alone:
  Wi-Fi stays up) in a plain `ResourceScope` for the scan; its own init/deinit is gone. The watch
  Sentinel app declares `bluetooth_app_resources`. Fixed on the way: the web BLE scan's busy list
  missed the watch name "BLE Scanner", so it ran alongside the watch app on the same radio.

### Step 10 — Audio player task on demand (frees 16 KB)
- Goal: the `app/play` task exists only while an audio app holds the audio resource.
- Files: `lifecycle/resources/audio_player_resource.{h,cpp}` (create task + queue on acquire,
  signal and delete on release); `hal_interface.cpp` boot no longer creates it; audio apps
  (Step 0 list) declare `audio_app_resources[]`.
- Risk: something queues to `playerQueue` outside an audio app (notification sounds?) — Step 0
  must list callers; give such callers a `ResourceScope`.
- Manual: Music Player plays/stops; serial `free_internal` up by ~16 KB when no audio app open.
- Commit: `feat(lifecycle): audio player task runs only while an audio app is open`
- Done as (the design notes' way — beeps, the boot sound and the web audio tool play outside
  apps, so it is not an app lease): pure `lifecycle/worker_state.{h,cpp}` decides under one lock
  when an on-demand worker starts and exits, so a request can never be left queued with no worker
  (13 host tests, one racing ~800 requests across threads). `lifecycle/platform/audio_worker_esp.cpp`
  supplies the FreeRTOS calls: the first request starts `app/play` (same name, priority, 16 KB
  stack, same queue), it exits after 10 s with nothing to play, `hw_sleep` stops it as before.
  `hal_interface.cpp` only swaps hooks. Logged with internal RAM: "audio worker started (−16 KB)",
  "exits after 10 s idle", "can't start (no room …, request dropped)". Trade-off: a start needs a
  free 16.7 KB block, so with RAM short (e.g. Bluetooth up) a beep or track can be dropped, logged.
  The simulator builds without the player (`EXCLUDE_AUDIO_PLAYER`): device-only behaviour.

### Step 11 — `memory_probe` + `radio_coexistence` (pure logic)
- Goal: the coexistence decision, fully tested, not yet wired.
- Files: `lifecycle/memory_probe.{h,cpp}`, `lifecycle/radio_coexistence.{h,cpp}`:
  ```c
  typedef enum { COEX_PROCEED, COEX_PAUSE_WIFI_FIRST, COEX_REFUSE } coex_action_t;
  coex_action_t radio_coexistence_for_bluetooth(internal_ram_t ram, wifi_state_t wifi,
                                                size_t bluetooth_needs, size_t wifi_frees);
  ```
- Tests: `enough_ram_proceeds`, `short_ram_with_wifi_pauses`, `short_ram_without_wifi_refuses`,
  `pausing_not_enough_refuses`, `fragmented_ram_uses_largest_block`.
- Commit: `feat(lifecycle): radio coexistence decision for Bluetooth vs Wi-Fi`

### Steps 11–12 groundwork — Wi-Fi gate and network link (done, no behaviour change)
The split policy replaces `radio_coexistence`; the Wi-Fi track landed, with nothing hushing yet:
- pure `lifecycle/resource_gate.{h,cpp}`: a runner up while wanted (soft) or required (hard) and
  not hushed (named); hush is refused while something requires the gate, require while hushed. Since
  2026-12-26 a want also waits when the runner does not start: the main loop tries again every 5 s
  (`resource_gate_retry`) until it runs, nobody wants it or something hushes it. Logged once each way.
- `web_server_link_down/up` (`web_core.cpp`): transport, mDNS and the access point only; the tools
  timer (automation), the paired seat and the PIN stay; the monitor skips while down (no fallback
  AP, no idle-off count); up resets the idle clock. Sim hook `POST /api/_dev/network`.
- `lifecycle/resources/wifi_resource*.cpp`: the gate's runner = {radio (down: `WiFi.mode(WIFI_OFF)`),
  rejoin (`station_rejoin`: up rejoins only if the station was on a network when it went down, so a
  user's "off" survives a pause), web link}. Boot wants it where it always rejoined
  (`factory.ino`), the web desktop while it runs; boot order unchanged.

### Step 12 — Wi-Fi pause resource (user-visible; confirm decision first)
- Goal: Bluetooth apps pause Wi-Fi only when RAM is short.
- Files: `lifecycle/resources/wifi_pause_resource.{h,cpp}` (acquire: ask `radio_coexistence`; on
  `COEX_PAUSE_WIFI_FIRST` stop web server + `WiFi.mode(WIFI_OFF)`, remember to resume; release:
  resume Wi-Fi + web server), `app_resource_sets.cpp`: `bluetooth_app_resources[] =
  { &wifi_pause_when_short, &bluetooth_resource, NULL }`; a status notice on the watch.
- Tests: host — with fake probe/wifi hooks: `pauses_and_resumes`, `does_not_resume_if_not_paused`.
  Sim — web desktop reconnects after closing BLE Scanner.
- Commit: `feat(lifecycle): Bluetooth apps pause Wi-Fi when internal RAM is short`
- **Done as (2026-11-29), the split policy instead of the RAM gate above:** `bluetooth_resource` =
  chain [`wifi_yields_to_bluetooth`, stack]; `wifi_yields_to_bluetooth` = chain [`stop_first` on the
  web Wi-Fi tool claim ("Stop Wi-Fi Sniffer first."), the end of the desktop's open requests (since
  2026-12-26, see "Exclusive mode" in `docs/next-step-sd-apps-and-memory.md`), the Wi-Fi gate's hush in Bluetooth's name].
  The runner's new last part `wifi_pause_notice` publishes `system.wifi.pausing {by, app}` while the
  link is still up and logs `wifi: paused for '<app>' (Bluetooth)` / `wifi: back after '<app>'`
  (since 2026-12-26 the event is a step of the pause, before the requests end: `announced_pause`,
  and `pause_log` writes the lines; the link has a gate of its own, `web_link_gate`);
  `open_app_lease` now records its app's name for it. The web BLE tools keep the stack alone. The
  desktop puts a "Wi-Fi paused" note in its tray and names the app in the reconnect banner.
  Tests: host `stop_first` (5) and lease names (3); sim API 476/476 (pause, event, return,
  rollback on a refused stack, web BLE scan keeps Wi-Fi, refused while the Sniffer runs); sim UI
  202/202. Not run on a watch.

### Step 13 — Wi-Fi tool apps
- Goal: Sniffer, Airspace, Sentinel, Presence, Deauth, Beacon, Evil Portal, WiFi Analyzer hold
  `wifi_radio_resource`; release restores the web desktop's mode.
- One commit per 2–3 apps (keep diffs small). Sim API suite per commit.
- Commit(s): `feat(lifecycle): <apps> hold the Wi-Fi radio through their lease`

- **Done as (2026-11-29):** 13a — `wifi_app_resources` (a require on the gate) on WiFi, WiFi
  Analyzer, WiFi Tools, Wardrive, Net Radio and the six Wi-Fi Security apps (Walkie Talkie is LoRa,
  not Wi-Fi). 13b, the user's choice "off unless still needed": `saved_want` (a pure block) makes
  the user's Wi-Fi switch a want saved in `config/wifi_switch.json` (no file = on), replacing boot's
  permanent want; off gives back only that want, so the radio stops once the web desktop (while it
  runs) and Wi-Fi apps (while open) don't want it either. The station rejoins only while the switch
  is on. The quick-settings tile shows and drives the switch; the WiFi app's switch, its connect,
  an NFC Wi-Fi tag and phone setup turn it on/off too. Sim hook `POST /api/_dev/wifi-switch`.
  Tests: host `saved_want` (6); sim API 485/485; the real tile tapped on the simulator screen.

### Step 14 — NFC resource
- Goal: NFC front-end initialised only while an NFC app (or web NFC tool scope) holds it;
  `LilyGoNfc` buffers via `psram_object` / allocated on acquire.
- Commit: `feat(lifecycle): NFC front-end held only while an NFC app is open`
- Done as: `lifecycle/owner_claim.{h,cpp}` (pure: a counted resource one owner at a time may
  hold; another owner is refused, "NFC is in use by the web desktop.", unless the holder's claim
  has a `let_go`, which is asked first). `lifecycle/resources/nfc_resource.{h,cpp}` + `_esp`/`_sim`
  halves: the counted `nfc_resource` "NFC" over the front-end. Taking it is ownership only (no
  power change: the apps still switch the field on per read / per share); the last release runs
  `hw_stop_nfc()` (stop + power off) and logs "NFC stopped and powered off". NFC and NFC Card
  declare `nfc_app_resources` (an open app can't be asked to let go). The web NFC reader holds its
  own claim while it scans, with `let_go` = its `reader_stop`, so an NFC app opening ends the
  desktop's scan first ("The watch UI wins", docs/web-api.md); `tools_busy`/`APPS` stay beside it.
  `LilyGoNfc` (9.9 KB .bss) is not moved: its buffers are touched only by the CPU in the loop task
  (SPI through `SPIClass::transfer`, CPU FIFO; the IRQ only flags the driver object), so PSRAM
  looks safe, but it is a library global (`src/nfc`): its own commit, checked on a watch.

### Step 15 — Web server stack sizing
- Goal: remove the "≥ 80 KB free → 12 KB stack" growth in `web_transport_esp.cpp:326-331`
  (it eats RAM freed by the other steps); use one fixed lean config, verified by the sim suite.
- Commit: `fix(web): fixed lean httpd config instead of sizing from free RAM`
- Done as (Wi-Fi track): 6 KB stack, 4 sockets, fixed — what always ran once Wi-Fi was up. Risk
  for FIDO builds only: the web FIDO2 register/authenticate route keeps 2 × 2 KB on the httpd stack
  plus mbedTLS ECDSA (`web_tool_fido2.cpp`), as tight as before; move those buffers to the heap.

### Step 16 — Cleanup
- `ble_guard.cpp`: diagnostic `ESP_LOGE` start/stopped lines → `ESP_LOGI`; thresholds from the
  Step 0 measurement. Update `docs/testing-coverage-map.md` and this plan's status.
- Commit: `chore(lifecycle): quiet diagnostics, document the lifecycle`

---

## 3b. Findings outside the steps (2026-11-29)
- **Fixed — busy lists missed the watch's app names.** `tools_holder` compared the open app's
  registry name with lists of `register_app` names, but the watch renames a few apps
  (`watch_app_names`: "BLE Scanner", "Walkie Talkie", "LoRa Hub"), and the net tool listed names no
  app has ("Network Tools", "Wi-Fi Analyzer"). Web tools kept running beside the watch app that
  owns the same radio. Now `ui_app_register_name()` reverses the rename and lists match either;
  the mock mirrors it.
- **Fixed — `web_ui_run` could run a job after its caller gave up.** On timeout (3 s) the job
  stayed queued and ran later; ~40 callers capture locals by reference (`[&]`), so a busy UI thread
  turned that into a write to a returned stack frame. Now `lifecycle/ui_job_queue`: `web_ui_call`
  (the `[&]` callers) takes back a job that has not started by the timeout; `web_ui_run` keeps the
  late run for fire-and-forget jobs (reboot, OTA commit/rollback). New code never captures by
  reference in `web_ui_run`.
- **Fixed — the simulator's CSI dev hook built LVGL objects on a web thread** (a triggered
  presence alarm's message box), which corrupted LVGL's heap: the intermittent simulator segfault.
  Found with a ThreadSanitizer build (handoff). The hook now steps the detector on the UI thread.
- **Open — `tlora_pager` doesn't build** (`ui_nucleo_tools.cpp` uses web types without
  `FACTORY_WEB`; `ui_nrf24.cpp` `save_nrf24_capture`). Pre-existing; the BLE HID objects compile there.
- **Note — BLE HID is compiled out on the Ultra** (no keyboard or trackball: `EXCLUDE_BLE_HID` in
  `hal_interface.h`); its migration matters for the T-Deck / Pager builds.

## 4. Definition of done
- Every heavy app declares its resources; no app starts/stops BLE, the audio task, NFC or Wi-Fi
  mode on its own.
- Closing any heavy app returns internal RAM to its pre-open level (±2 KB) — checked by serial log.
- BLE Scanner, BLE HID, PAW Mouse open with the web desktop running (pausing Wi-Fi if needed),
  never reboot the watch.
- Host tests cover counter, lease, scope, coexistence, resource adapters; run in one script.
- `twatch_ultra` and `emulator_watch_ultra` build; sim `web_api_test.mjs` shows no new failures
  (known-flaky set excepted — see memory "web-testing-gotchas").
- No new file over ~200 lines; no behaviour-switching bool parameters.

## 5. Risks
- **Exit not called on every path** (sleep, crash recovery, app switch) → resources leak.
  Step 0 must find all paths; `app_launch_close` must be the only way out.
- **Web tools run outside the app lifecycle** → they need `ResourceScope`, or they fight apps for
  the same radio.
- **Wi-Fi pause** drops the web desktop; resume must also restore AP/fallback state.
- **Audio from outside apps** (alarms, notifications) if the player task is gone.
- **Same PlatformIO build dir** shared between sessions/envs — builds wipe each other.
