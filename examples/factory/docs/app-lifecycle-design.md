# App resource lifecycle: design

Status: design notes; the build follows [`app-lifecycle-plan.md`](app-lifecycle-plan.md). Branch
`refactor/app-lifecycle`. The code uses the readable names from the plan's "Names" table
(`app_resource_t` for `resource_t`, `resource_counter` for `res_counted`, `app_t.resources` for
`needs`, …); the structure below is unchanged.

Goal: a heavy app (Bluetooth, Wi-Fi, NFC, audio) takes its hardware when it opens and gives it
back when it closes, the way NucleoOS does on the Cardputer. Light apps don't change. Internal
RAM (about 40 KB free at runtime) goes to whatever is running now, not to everything that ever ran.

## 1. What is there today

**App model.** `app_t` is `{ setup_func_cb, exit_func_cb, user_data }` (`ui_define.h:260-264`).
`register_app(name, icon, app)` fills the registry (`ui_main.cpp:1130`). The per-name side tables
(`app_categories`, `watch_app_names`) are keyed by name. Launch paths: the app list
(`ui_app_list.cpp:189`), face slots (`ui_watch_face.cpp:109`), quick settings
(`ui_quick_settings.cpp:183`), the face editor (`ui_watch_face_edit.cpp:331`) and the simulator's
`FACTORY_SIM_APP` (`ui_main.cpp:2450`). All of them go through `watch_shell_launch`
(`ui_watch_shell.cpp:213`), which sets `view = WATCH_VIEW_APP` and calls `ui_launch_app`
(`ui_main.cpp:732`). That function runs `setup_func_cb` inside a `try`. If setup throws, it runs
`exit_func_cb`, cleans the page and calls `menu_show()` (`ui_main.cpp:745-766`).

**Exit.** The launcher never calls `exit_func_cb` on a normal exit. That is the only call
(`ui_main.cpp:755`). Each app's back handler (an edge swipe or a back button) runs its own
`cleanup(); destroy_page(); menu_show();`, for example `ui_ble_scanner.cpp:1140-1146` and
`ui_ble_hid.cpp:289-294`. `menu_show()` (`ui_main.cpp:630`) is the single exit point that every
app passes through (75 calls in 63 files), and it calls `watch_shell_on_app_exit()`
(`ui_watch_shell.cpp:227`). **This is where the launcher releases.** It runs after the app's own
cleanup.

**Ownership mechanisms that already exist.** `ble_stack_begin/end` (`ble_guard.cpp:23,51`),
`tools_wifi_claim/release` (`web_tools.h`, an exclusive owner for promiscuous/AP use), and
`tools_holder/tools_busy(APPS)`, which check web tools against the name of the open app.

### Apps and the heavy resources they use

| App(s) | Resource | Start today | Stop today |
|---|---|---|---|
| BLE Scan | NimBLE | `ble_stack_begin` at scan start (`ui_ble_scanner.cpp:538`) | `ble_stack_end` in cleanup (`:1104`) |
| BLE HID (PAW Mouse is not registered) | NimBLE + GATT server | async task, 6 KB stack (`ble_hid_helper.cpp:456`) → `ble_stack_begin` (`:91`) | none: `stop()` (`:478`) stops advertising only, and `ble_stack_end` skips while a server exists (`ble_guard.cpp:53`) |
| web BLE scan | NimBLE | `web_tools_hw.cpp:695` | `deinit` if it started the stack (`:719`) |
| WiFi, WiFi Analyzer, WiFi Tools, Wardrive | Wi-Fi STA scan/join (`hal_interface.cpp:3392`) | the driver is always on | never |
| Net Radio | Wi-Fi joined + audio player task | `hw_set_network_audio_stream_play` (`hal_interface.cpp:3841`) | stream ends; task stays |
| Walkie | Wi-Fi + ESP-NOW + I2S + 2 tasks | `ui_walkie.cpp:282,312,1243` | tasks deleted (`:733`) |
| Sniffer, Airspace, Sentinel, Presence, Evil Portal, Deauth, Beacon | Wi-Fi promiscuous/AP | `tools_wifi_claim` (e.g. `web_tool_airspace.cpp:214`) | `tools_wifi_release` |
| NFC, NFC Card (+ web NFC) | ST25R3916 power + service | `hw_start_nfc_discovery/emulation` (`hal_interface.cpp:2274,2285`) | `hw_stop_nfc` powers it off (`:2299`) |
| Music, Player, web audio, beeps, boot sound | `app/play` task, 16 KB | created at boot (`hal_interface.cpp:2381`) | only `hw_sleep` (`:4136`) |
| Recorder, Mic, I2S Test, Music Eyes | I2S in + own task | per app (`ui_recorder.cpp:479`, `ui_i2s_test.cpp:389`) | per app |
| NES | 8 KB + 4 KB tasks (`ui_nes.cpp:485,814`) | per app | `exit_func_cb` is NULL |
| GNSS, Track Log, LoRa, Sub-G, IR, NRF24 | power/UART/SPI, little RAM | at boot (`instance.begin`) | — (out of scope: battery, not RAM) |
| FIDO2 Key | `fido2` task, 10 KB (`fido2_device.cpp:133`) | boot (FIDO builds) | never |

### Who owns Wi-Fi today

No one owns it. `setup()` always starts the driver (`WiFi.mode(WIFI_STA)`, `factory.ino:137`) and
always rejoins the last saved network (`factory.ino:178`). It starts the web server only when it is
enabled (`:180`). The web monitor starts a fallback AP after 20 s with no STA join
(`web_core.cpp:866` → `web_transport_esp.cpp:526`). The quick-settings toggle only joins or leaves
a network (`ui_quick_settings.cpp:116-123`). The driver is never turned off. Provisioning and the
security tools take `tools_wifi_claim`.

**Pausing Wi-Fi while a BLE app runs breaks the following.** The web desktop session (WebSocket,
file transfer, screen mirror, pairing window) drops. Three traps need handling:
- `web_server_stop()` also calls `web_tools_stop()` (`web_core.cpp:1291`), which stops the tools
  timer that runs the **automation rule engine**. A pause must take down the link only.
- The monitor would start the fallback AP during the pause (`web_core.cpp:866`).
- The idle-off timer would count the pause as idle (`web_core.cpp:869-882`).

A web-started Wi-Fi tool (one that holds a claim) cannot be paused. The NTP sync runs once on
GOT_IP, so it is unaffected.

### Remaining internal-RAM consumers

- **Resident task stacks** (all internal: `CONFIG_SPIRAM_ALLOW_STACK_EXTERNAL_MEMORY` is off):
  Arduino loop 30 KB (`hal_interface.cpp:910-913`), `app/play` 16 KB, `fido2` 10 KB, and httpd
  12 KB, or 6 KB when free internal RAM is under 80 KB (`web_transport_esp.cpp:313,322-326`). The
  Wi-Fi driver, lwIP and the BT controller/NimBLE host (when on) add their own stacks and buffers.
- **Static data/.bss in 0x3FC88000–0x3FD00000:** about 113 KB. This is from an ELF built *before*
  9f4e81f (10:12 vs 10:35), so re-check it on a fresh build. App and library symbols of 1 KB or
  more that could move to PSRAM, about 30 KB in total:
  - `LilyGoNfc` 9.9 KB (`src/nfc/LilyGoNfcService.cpp:519`)
  - beacon `s_campaign` 5.6 KB and `s_custom_ssids` 2.1 KB (`web_tool_beaconspam.cpp:41,56`)
  - `NFCReader` 2 KB
  - `s_pcm_buffer` 2 KB (`hal_microphone_waveform.cpp:15`)
  - GNSS copies of 1.7 KB ×2 and 1.1 KB ×3 (`ui_gnss.cpp:84`, `web_tools_hw.cpp` gnss reads)
  - sniffer `s_aps` 1.5 KB (`web_tool_sniffer.cpp:59`)
  - `capture_names` 1.5 KB (`ui_nfc_emulation.cpp:72`)
  - `picker_lines` 1.2 KB (`ui_watch_face_edit.cpp:134`)
  - `dns_table` 1.2 KB, `web_hw_mic_read::raw` 1.3 KB
  - `lv_global`, `g_cnxMgr` and `ftm_initiator` belong to LVGL or IDF and stay.

## 2. Building blocks

Each block is one small file pair. The blocks marked **pure** include only `<stddef.h>`,
`<stdint.h>` and `<stdio.h>`: no Arduino, IDF or LVGL. All acquire and release calls run on the UI
(LVGL) thread. Web code goes through `web_ui_run`.

| File | Purpose (one line) | Pure |
|---|---|---|
| `res_resource.h` | `resource_t`: a name plus acquire and release, with its own context | yes |
| `res_counted.{h,cpp}` | A shared resource: brings it up for the first holder, down after the last | yes |
| `res_chain.{h,cpp}` | Acquires a NULL-terminated list in order, rolls back in reverse on failure | yes |
| `app_lease.{h,cpp}` | The open app's chain: taken at launch, returned at `menu_show` | yes |
| `res_gate.{h,cpp}` | Runs a resource while someone wants it and nobody holds it quiet. If it does not start, it is tried again every 5 s | yes |
| `coex_wifi_yields.{h,cpp}` | Coexistence policy: Bluetooth quiets the Wi-Fi gate | yes (owner query injected) |
| `worker_state.{h,cpp}` | On-demand worker: spawn on request, exit after idle, race-free | yes |
| `background_jobs.{h,cpp}` | Jobs on a capped number of worker tasks: past the cap they wait, a failed start is retried, none is dropped | yes |
| `core/lifecycle/pausable_work.{h,cpp}` | Work other tasks may only do while it is not paused; a pause waits for what runs, then breaks it off | yes |
| `core/lifecycle/lock_break.{h,cpp}` | Gives a lock back completely while its holder waits, however often it was taken | yes |
| `boot_marks.{h,cpp}` | Internal RAM after each step of start-up, logged and listed in `/api/monitor` | yes |
| `station_recovery.{h,cpp}` | When the station joins its network again, and when the watch opens its own access point | yes |
| `station_log.{h,cpp}` | Which Wi-Fi failures are worth a line of the log | yes |
| `res_bluetooth.cpp` | `res_ble_stack` (counted `ble_guard`) and `res_bluetooth` (chain: coex + stack) | no |
| `res_wifi.cpp` | The Wi-Fi gate and its runner chain: driver, rejoin, web link | no |
| `res_nfc.cpp` | `res_nfc` (counted: power on / `hw_stop_nfc`) | no |
| `audio_worker.cpp` | `app/play` started by its first request, exits after 10 s idle, or at once for a pause of the audio | no |
| `res_sim.cpp` | Simulator fakes for the concrete resources, plus `/api/_dev/resources` | no (POSIX) |

```c
/* res_resource.h */
typedef struct { char text[80]; } res_why_t;           /* one line the user can read */
typedef struct resource resource_t;
struct resource {
    const char *name;                                   /* "Bluetooth": messages and logs */
    bool (*acquire)(const resource_t *self, res_why_t *why);   /* false: why says what failed */
    void (*release)(const resource_t *self);            /* never fails */
    void *ctx;                                          /* the block's state: counter, part list, gate */
};
```

Composition comes from ready-made acquire/release pairs, never from flags:
- `res_counted_acquire/release`: `ctx` is a `res_count_t { const resource_t *inner; uint8_t holders; }`.
- `res_chain_acquire/release`: `ctx` is a `const resource_t *const *parts`.
- `res_gate_want/unwant` (soft: counts and runs when it can), `res_gate_require/unrequire` (hard:
  fails while the gate is quiet), `res_gate_hush/unhush`. For all three, `ctx` is a
  `res_gate_t { const resource_t *runner; uint8_t wants, hushes; bool running; const char *hushed_by; }`.

These are separate functions for separate meanings. No call takes a boolean "mode" parameter.

**Concrete resources.** Each one is a few lines of `const` data:
```c
static res_count_t ble_count = { &ble_stack_raw };      /* ble_stack_begin / ble_stack_end */
const resource_t res_ble_stack = { "Bluetooth", res_counted_acquire, res_counted_release, &ble_count };
static const resource_t *const bt_parts[] = { &coex_wifi_yields, &res_ble_stack, NULL };
const resource_t res_bluetooth = { "Bluetooth", res_chain_acquire, res_chain_release, (void *)bt_parts };
```
- `res_wifi` is `require` on `wifi_gate`. The gate's runner is the chain `{ wifi_driver
  (WiFi.mode STA / OFF), wifi_rejoin (hw_wifi_autoconnect when the user wants Wi-Fi), a want on
  `web_link_gate` }`.
- An app that wants services to rest while it is open puts a `PausedServices` first in its list
  (`paused_services`): background scans, audio, the web desktop, Wi-Fi.
- `web_link_gate` runs the link of the web desktop (web_server_link_up/down) while Wi-Fi runs and no
  open app pauses the desktop alone. A server that does not start leaves Wi-Fi up; both gates are
  tried again every 5 s while they are wanted.
- The web desktop holds a soft `want` while it runs. The quick-settings toggle holds a soft `want`
  while it is on.
- `web_server_link_down/up` is new in `web_core.cpp`. It stops and starts the transport, mDNS and
  the AP only. It keeps the tools timer, the paired seat and the PIN, and up resets the idle clock.
- Before the link goes down the open requests end (`web_requests.h`): 0.3 s to finish by themselves, then their
  sockets are shut down, 0.7 s more. A firmware upload is not cut off. If one runs, or a request does not end, the
  Bluetooth app is refused and Wi-Fi stays. The server is stopped with the board lock given back, because its
  requests need that lock to finish. Each wait for it has a limit (`web_stop_times.h`): when its thread does not let go
  in time, the server runs on, and turning the web desktop off is refused.

**How an app declares its resources.** Add one field at the end of `app_t`:
`const resource_t *const *needs;`. It is a NULL-terminated list, and NULL means a light app. Every
existing initializer, including the positional `{ NULL, NULL, NULL }` ones
(`ui_nucleo_tools.cpp:972`), stays valid. Example:
```c
static const resource_t *const ble_scan_needs[] = { &res_bluetooth, NULL };
app_t ui_ble_scanner_main = { .setup_func_cb = ..., .exit_func_cb = ..., .user_data = NULL, .needs = ble_scan_needs };
```

**Where the launcher acquires and releases.** `ui_launch_app` calls `app_lease_take(app->needs,
&why)` *before* it pushes the accent and calls setup. `menu_show()` calls `app_lease_return()`
*after* the app's own cleanup has run, so the order is: scan stopped → stack deinit. The
throw-during-setup path also reaches `menu_show()`, so it releases too. `app_lease_return` with
nothing held does nothing.

**Failure.** The app does not open. `ui_launch_app` returns `false` and shows
`ui_msg_pop_up("Can't open BLE Scan", why.text)`, for example "Not enough memory for Bluetooth
(31 KB free)." or "Stop Wi-Fi Sniffer first." `watch_shell_launch` puts `view` back to the view
it came from, so the next tap works. The grid UI stays on the menu because `menu_hidden` is never
called.

## 3. Wi-Fi / Bluetooth coexistence

The policy is one resource: `coex_wifi_yields`. Its acquire refuses while a Wi-Fi tool claim is
held (an injected `const char *(*wifi_tool_owner)(void)` gives the reason). Otherwise it calls
`res_gate_hush(&wifi_gate, "Bluetooth")`. Its release calls unhush. Before the open requests end and
the link goes down it publishes `system.wifi.pausing {by, app}`, so the desktop can say why it went
offline (`announced_pause`; an app that pauses Wi-Fi or the desktop takes the same steps).
Changing the policy means editing one line of `bt_parts`.

- **A. Wi-Fi yields to Bluetooth (recommended).** While a watch app holds Bluetooth, the Wi-Fi
  driver and the web link are down.
  - For: the Wi-Fi driver's buffers and the httpd stack are freed *before* the controller
    allocates. The controller can't assert later when Wi-Fi traffic grows its dynamic buffers.
    Behaviour is the same every time, and only four states need tests.
  - Against: the web desktop is offline for the app's lifetime and reconnects once it closes.
    Transfers and mirroring in progress drop.
- **B. RAM-gated coexistence.** Keep Wi-Fi when internal RAM passes the check.
  - For: the desktop stays up when there is room.
  - Against: pass or fail depends on fragmentation at that moment. A pass can still assert
    mid-session, and the behaviour changes from run to run.
- **C. Ask the user each time.** It costs an extra tap every time, which is a poor default on a
  watch.

The one feature that needs both radios is the web BLE scan. It keeps B's semantics: it acquires
`res_ble_stack` directly (`ble_stack_begin`'s RAM gate, without pausing Wi-Fi) through
`web_ui_run`. If a watch BLE app opens during that scan, the counted stack stays up and only Wi-Fi
pauses.

## 4. Tests

- **Host, pure blocks:** `tools/lifecycle_host_test.cpp` plus `tools/run_lifecycle_host_test.sh`,
  built with `c++ -std=c++17 -Wall -Werror -fsanitize=address,undefined`. It uses the same
  `check()` style as `tools/fido2_host_test.cpp`. Fakes are `resource_t` values that append to a
  call log (`"+A +B -A"`) and can be told to refuse. Cases:
  - **counted:** a single bring-up for N holders; down only after the last holder; a failed inner
    acquire leaves `holders == 0` and passes `why` through; an extra release is ignored.
  - **chain:** acquires in order; a failure at part k releases k-1…0 in reverse; NULL or empty
    lists succeed; release runs in reverse.
  - **lease:** take, then return; return without take; a refused take holds nothing; take while
    something is held returns the old lease first.
  - **gate:** a want starts the runner; hush stops it; unhush restarts it; require fails while
    hushed, with `hushed_by` in `why`; a runner start failure leaves the counts unchanged; nested
    hushes.
  - **coex:** refused while a tool owner is set.
  - **worker_state:** spawn once, exit after idle, a request during exit respawns, no lost
    message.
- **Simulator:**
  - `res_sim.cpp` binds fakes. The Wi-Fi runner only records state, so the sim web server keeps
    serving.
  - `GET /api/_dev/resources` returns `{"Bluetooth":1,"Wi-Fi":{"wants":1,"hushes":1,"running":false},…}`.
  - `POST /api/_dev/launch {name}` opens an app; back uses the existing `/api/input` edge swipe.
  - `POST /api/_dev/refuse {resource}` makes the next acquire of that resource fail.
  - A new `lifecycle` section in `tools/web_api_test.mjs` asserts holders while an app is open,
    zero after back, the refusal pop-up text (`/api/screen`), and that no app opens after a
    refusal. The mock device (`web_mock_device.mjs`) skips this section, as it does other `_dev`
    routes.
- **Device:** each stage logs `free_internal` and `largest_internal` at app open and close.
  `/api/monitor` gains the fields `heap_internal_free` and `heap_internal_largest`.

## 5. Stages (one commit each; smallest risk first)

1. **Measure.** Log internal free and largest at launch and in `menu_show`. Add the two
   `/api/monitor` fields (`web_tools_hw.cpp:46`). Add `tools/internal_ram_report.py`: the nm
   filter above, listing symbols of 1 KB or more. Test: web_api_test asserts the fields. Verify:
   record baselines on the device (face, web on/off, each heavy app).
2. **Pure blocks and the runner.** `res_resource.h`, `res_counted`, `res_chain`, `app_lease`, the
   host test and the script. The firmware doesn't call them yet.
3. **Launcher wiring.** Add `app_t.needs` (NULL everywhere), take the lease in `ui_launch_app`,
   return it in `menu_show`, add the refusal pop-up and the view reset in `watch_shell_launch`,
   and add `res_sim.cpp` with the three `_dev` routes. Test: the `lifecycle` section with a
   sim-only refusing test resource. Verify: every suite passes unchanged, and apps open from the
   list, face slots and the shade.
4. **Bluetooth for BLE Scan.** `res_ble_stack` and `res_bluetooth` (without coex for now). BLE
   Scan declares it and drops its own begin/end calls (`ui_ble_scanner.cpp:538,1104`). The web
   BLE scan acquires `res_ble_stack` through `web_ui_run`. Verify: open and close 20 times; free
   internal RAM returns to the stage 1 baseline (±1 KB); low RAM shows the message instead of a
   reboot.
5. **BLE HID on the lease.** The lease starts the stack synchronously. Remove the `bleHid` start
   task (`ble_hid_helper.cpp:456`) and the race in its timed wait (`:478`). On stop, drop the
   server and characteristic pointers so `deinit` can run. Verify: pair with a phone, type,
   close, check free RAM is back, reopen, and the bonded host reconnects.
6. **Wi-Fi gate, no behaviour change.** Add `res_gate` and its tests, and the `res_wifi.cpp`
   driver runner. Boot holds a soft `want` (as today), and the web desktop holds a `want` while it
   runs. Verify: boot, rejoin, the web desktop, the shade toggle and phone provisioning all work.
7. **Split the web link.** Add `web_server_link_down/up`, join it to the runner chain, skip
   `web_plat_net_tick` while hushed, and reset the idle clock on up. It is never hushed yet, so
   nothing changes.
8. **Coex policy (behaviour change).** `bt_parts = { &coex_wifi_yields, &res_ble_stack }`, plus
   the `system.wifi.pausing` event. Verify:
   - The internal RAM gained while BLE Scan is open.
   - The desktop reconnects after exit without a PIN.
   - An automation rule fires during BLE Scan.
   - BLE Scan is refused with a message while the web Sniffer runs.
9. **Wi-Fi apps declare `res_wifi`.** WiFi, Analyzer, Tools, Net Radio, Wardrive, Walkie and the
   security tools declare it. The shade toggle becomes a persisted `want`, so when nobody wants
   Wi-Fi the driver is off (`factory.ino:137` no longer starts it). Verify: toggle off → RAM goes
   up; the WiFi app scans with the toggle off; the driver is off again after exit.
10. **Audio worker on demand.** `worker_state` and its tests, plus `audio_worker.cpp`: the queue
    stays and the task comes and goes. `hw_sleep` calls the worker stop. Verify: boot sound,
    GNSS/LED beeps, Music, Net Radio, and 16 KB back after 10 s idle.
11. **NFC resource.** NFC and NFC Card declare `res_nfc`, and `web_tool_nfc` acquires the same
    one. Later, the `LilyGoNfc` buffers can be allocated in PSRAM on first acquire (this is a
    library change, so it gets its own commit).
12. **Statics to PSRAM.** Move the remaining ≥1 KB symbols from section 1 with `psram_array`, one
    file group per commit. Skip anything a DMA reads or writes directly (check `s_pcm_buffer`'s
    I2S path first). Verify with `internal_ram_report.py`.
13. **Loop stack.** Log the loop's high-water mark (`uxTaskGetStackHighWaterMark`) after NES,
    Scripts, Terminal, Automation and BLE Scan. Only then shrink the 30 KB, keeping a 4 KB
    margin. Keep it a separate commit that can be reverted.

## 6. Risks to watch

- **Release order.** If an app calls `menu_show()` before its own cleanup, the lease tears down
  hardware the app is still using. Audit the back handlers of every app that declares resources,
  in the stage that adds them.
- **Repeated BLE deinit/init on NimBLE-Arduino 2.x.** Run 20 cycles and watch free internal RAM
  drift. Bonds in NVS must survive.
- **`WiFi.mode(WIFI_OFF)` on core 2.0.17.** Confirm it reaches `esp_wifi_deinit` and that RAM
  comes back. Event handlers registered at `factory.ino:136` must keep working after restart.
- **Web desktop across the pause:** the WebSocket reconnect, the seat and PIN kept, the idle-off
  timer, no AP while hushed, and the httpd stack-size heuristic at restart
  (`web_transport_esp.cpp:322`).
- **Thread rule.** Acquire and release only on the UI thread. Scan tasks and server handlers
  marshal through `web_ui_run`. Add a debug assert.
- **Two kinds of exclusivity.** The name lists (`tools_busy`) and the counted resources stay side
  by side until each tool moves over. Don't remove a name list in the same stage.
- **Simulator divergence.** The fakes must model refusal and hush, or the web tests stop covering
  the UI flow.
- **Flash budget (about 96%).** Keep the blocks tiny and check the image size at each stage.
  Sleep with a lease held behaves as it does today and is out of scope.
