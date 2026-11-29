# App resource lifecycle — step-by-step refactor plan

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
- **Nobody owns Wi-Fi today**: the driver starts at boot (`factory.ino:137`) and is never turned
  off; quick settings only join/leave a network.
- **BLE HID never stops Bluetooth**: `ble_stack_end` skips while a GATT server exists
  (`ble_guard.cpp:53`), and its async start task races with stop (`ble_hid_helper.cpp:456,478`).
  Step 8 must delete the server and join the start task before release.
- **Coexistence — two candidates, ask the user before Step 12:**
  (a) this plan: pause Wi-Fi *only when RAM is short*;
  (b) design notes: Wi-Fi *always* yields while a watch app holds Bluetooth (frees Wi-Fi buffers
  before the BT controller allocates, so it can't fail later under Wi-Fi traffic; automation keeps
  running; Bluetooth refused while a web Wi-Fi tool runs; the web BLE scan keeps both radios with
  the existing memory check). (b) is the more robust; recommended.
- **Step 1 first**: the design notes start with measurement (internal-RAM logging,
  `/api/monitor` free/largest-block fields, `internal_ram_report.py`) and simulator routes
  `/api/_dev/resources`, `/api/_dev/launch`, `/api/_dev/refuse` for integration tests — fold these
  into Steps 0–1 and 5–6.

Branch: work on a branch off `dev` (e.g. `refactor/app-lifecycle`), one commit per step,
firmware building and working after every step.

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
| httpd task stack | 6 KB or 12 KB | `web_transport_esp.cpp:313/329` — 12 KB when free internal ≥ 80 KB | while web server runs |
| Web desktop worker tasks | 12 KB each | `web_transport_esp.cpp:585` `web_plat_spawn` | per request, transient |
| `LilyGoNfc` object | 9.9 KB | `src/nfc/LilyGoNfcService.h:541` | yes |
| `lv_global` | 4.7 KB | LVGL | yes (keep) |
| `g_cnxMgr` | 3.8 KB | Wi-Fi connection manager | yes |
| `ftm_initiator` | 2.8 KB | Wi-Fi FTM tool | yes |
| `NFCReader` | 2.0 KB | NFC | yes |
| `s_custom_ssids`, `s_pcm_buffer` | 2 KB each | beacon spam, audio | yes |
| BT controller + NimBLE host task | ~30–40 KB (Step 0: measure) | `ble_guard.cpp` | while BLE runs |

### What exists already (building blocks to reuse)
- `ble_guard.{h,cpp}`: `ble_stack_begin(name, why, len)` checks internal RAM (36 KB free /
  12 KB contiguous) before `NimBLEDevice::init`, `ble_stack_end()` deinits unless a GATT server
  runs. Used by `ui_ble_scanner.cpp`, `ble_hid_helper.cpp`, `ui_paw_mouse.cpp`,
  `web_tools_hw.cpp`. BLE Scanner calls `ble_stack_end()` in `cleanup()`.
- `psram_static.h`: `psram_array<T, N>()` / `psram_object<T>()` — static storage in PSRAM.
- `CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL=1` in `LilyGoLib-PlatformIO/platformio.ini`
  (`[env:twatch_ultra]`): NimBLE host pools in PSRAM.

### App model today
- `app_t { app_func_t setup_func_cb; app_func_t exit_func_cb; void *user_data; }` —
  `ui_define.h` (~line 258).
- `register_app(name, icon, app_t *)` — `ui_main.cpp` (~line 1242), fills `app_registry[]`.
- Launch / exit path: launcher in `ui_app_list.cpp` + watch shell (`ui_watch_shell.h`) calls
  `setup_func_cb(parent)`; back / edge-swipe calls `exit_func_cb`. **Step 0: confirm the single
  place where setup and exit are invoked** — that is where the lease hooks in.

### App → resource table (partly known; Step 0 completes it)
| App(s) | Bluetooth | Wi-Fi radio | NFC | Audio task | Notes |
|---|---|---|---|---|---|
| BLE Scanner | ✔ | | | | stops BLE on exit today |
| BLE HID, PAW Mouse | ✔ (GATT server) | | | | verify they stop their server on exit |
| Wi-Fi Sniffer, Airspace, Sentinel, Presence, Deauth, Beacon, Evil Portal, WiFi Analyzer | | ✔ (promiscuous / AP) | | | Step 0: who restores the web desktop's Wi-Fi mode? |
| NFC Reader, NFC Card | | | ✔ | | Step 0: does NFC power down on exit? |
| Music Player, Net Radio, Recorder, Walkie | | (Net Radio) | | ✔ | |
| FIDO2 Key | ? | | | | Step 0 |
| Timer, Stopwatch, Calculator, Compass, Settings, … | | | | | light — no change |
| Web desktop (always on) | (BLE scan tool) | ✔ | (NFC tools) | | runs outside app lifecycle |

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
- Checklist:
  - [ ] The single launcher function(s) that call `setup_func_cb` / `exit_func_cb` (file:line);
        whether exit runs on every path (back button, edge swipe, sleep, app switch, crash recovery).
  - [ ] For each heavy app: which resources it starts, and whether it stops them on exit.
  - [ ] BLE HID / PAW Mouse: do they delete their GATT server on exit? (`ble_stack_end` skips
        deinit while `NimBLEDevice::getServer()` is non-NULL.)
  - [ ] Wi-Fi ownership: who starts STA/AP at boot (web desktop, provisioning, fallback AP in
        `web_transport_esp.cpp`), how Wi-Fi tool apps change the mode, who restores it.
  - [ ] NFC: what `LilyGoNfc` (9.9 KB) holds, whether the ST25R3916 is powered down on exit.
  - [ ] Audio: every caller that queues to `playerQueue` (`hal_interface.cpp`).
  - [ ] Measure BT cost: flash current `dev`, open BLE Scanner, read the `ble: start …` /
        `ble: started …` lines → real internal-RAM cost of the BT stack.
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

### Step 6 — `ui_resource_notice`
- Goal: when a lease fails, show the reason and don't open the app.
- File: `lifecycle/ui_resource_notice.{h,cpp}` — `void ui_resource_notice_show(const char *message)`
  (a short toast/sheet using existing ui_tools styles).
- Verify on sim with a test-only resource that always fails (registered only in the emulator
  build, e.g. under `#ifndef ARDUINO`, as its own file `lifecycle/resources/failing_resource_sim.cpp`).
- Commit: `feat(lifecycle): show why an app could not open`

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

### Step 8 — Migrate BLE HID and PAW Mouse
- Goal: same for GATT-server apps; their exit deletes the server so release can deinit.
- Files: `ble_hid_helper.cpp`, `ui_paw_mouse.cpp` (+ whatever Step 0 found), app registrations.
- Manual: pair as keyboard, close app, BLE Scanner still opens afterwards (stack was released).
- Commit: `feat(lifecycle): BLE HID and PAW Mouse release Bluetooth on exit`

### Step 9 — Web BLE scan through `ResourceScope`
- Goal: `web_hw_ble_scan` (`web_tools_hw.cpp`) uses `ResourceScope` instead of its own
  init/deinit pair.
- Tests: sim `web_api_test.mjs` BLE scan route.
- Commit: `refactor(lifecycle): web BLE scan uses ResourceScope`

### Step 10 — Audio player task on demand (frees 16 KB)
- Goal: the `app/play` task exists only while an audio app holds the audio resource.
- Files: `lifecycle/resources/audio_player_resource.{h,cpp}` (create task + queue on acquire,
  signal and delete on release); `hal_interface.cpp` boot no longer creates it; audio apps
  (Step 0 list) declare `audio_app_resources[]`.
- Risk: something queues to `playerQueue` outside an audio app (notification sounds?) — Step 0
  must list callers; give such callers a `ResourceScope`.
- Manual: Music Player plays/stops; serial `free_internal` up by ~16 KB when no audio app open.
- Commit: `feat(lifecycle): audio player task runs only while an audio app is open`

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

### Step 12 — Wi-Fi pause resource (user-visible; confirm decision first)
- Goal: Bluetooth apps pause Wi-Fi only when RAM is short.
- Files: `lifecycle/resources/wifi_pause_resource.{h,cpp}` (acquire: ask `radio_coexistence`; on
  `COEX_PAUSE_WIFI_FIRST` stop web server + `WiFi.mode(WIFI_OFF)`, remember to resume; release:
  resume Wi-Fi + web server), `app_resource_sets.cpp`: `bluetooth_app_resources[] =
  { &wifi_pause_when_short, &bluetooth_resource, NULL }`; a status notice on the watch.
- Tests: host — with fake probe/wifi hooks: `pauses_and_resumes`, `does_not_resume_if_not_paused`.
  Sim — web desktop reconnects after closing BLE Scanner.
- Commit: `feat(lifecycle): Bluetooth apps pause Wi-Fi when internal RAM is short`

### Step 13 — Wi-Fi tool apps
- Goal: Sniffer, Airspace, Sentinel, Presence, Deauth, Beacon, Evil Portal, WiFi Analyzer hold
  `wifi_radio_resource`; release restores the web desktop's mode.
- One commit per 2–3 apps (keep diffs small). Sim API suite per commit.
- Commit(s): `feat(lifecycle): <apps> hold the Wi-Fi radio through their lease`

### Step 14 — NFC resource
- Goal: NFC front-end initialised only while an NFC app (or web NFC tool scope) holds it;
  `LilyGoNfc` buffers via `psram_object` / allocated on acquire.
- Commit: `feat(lifecycle): NFC front-end held only while an NFC app is open`

### Step 15 — Web server stack sizing
- Goal: remove the "≥ 80 KB free → 12 KB stack" growth in `web_transport_esp.cpp:326-331`
  (it eats RAM freed by the other steps); use one fixed lean config, verified by the sim suite.
- Commit: `fix(web): fixed lean httpd config instead of sizing from free RAM`

### Step 16 — Cleanup
- `ble_guard.cpp`: diagnostic `ESP_LOGE` start/stopped lines → `ESP_LOGI`; thresholds from the
  Step 0 measurement. Update `docs/testing-coverage-map.md` and this plan's status.
- Commit: `chore(lifecycle): quiet diagnostics, document the lifecycle`

---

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
