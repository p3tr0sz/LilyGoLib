# Resource management: audit and plan

Status: **audit done by reading the code on `dev` (2026-12-23); the findings were not run on a watch; the memory numbers below were measured on one on 2026-12-24.**
Related: `activity-manager-design.md`, `app-lifecycle-handoff.md` (Memory headroom roadmap).

## Measured on the watch (2026-12-24)

T-Watch Ultra, `dev` plus `PSRAM_MALLOC_THRESHOLD = 64`, no SD card, read from `/api/monitor` and
`/api/logs` after 63 minutes of uptime with no reset.

| State | Internal free | Largest block | Before (handoff) |
|---|---|---|---|
| Wi-Fi joined, web desktop off | about 71 KB | 59 KB | not recorded |
| Wi-Fi joined, web desktop on | 55 KB | 43 KB | about 27 KB / 17 KB |
| Wi-Fi paused, before Bluetooth start | 93 KB | 74 KB | 78.7 KB / 38.9 KB |
| Bluetooth running (Wi-Fi paused) | 57 KB | 45 KB | 41.4 KB / 32.8 KB |

- Bluetooth start cost: 36.4 KB (unchanged, as expected).
- Three BLE Scanner open/close cycles: the largest block went 63,476 → 61,428 → 59,380 → 59,380 B
  and free dropped by 1.5, 0.4 and 0.5 KB. The steep per-cycle shrink recorded in the handoff
  (38.9 to 17.4 KB) did not appear, but three cycles is too few to call it flat.
- Lowest internal free since boot: 50.3 KB. PSRAM free: 8.0 MB of 8.3 MB.
- `loopTask` has 21.8 KB of its 30 KB stack never used (peak use about 8.2 KB). `httpd` has 2.4 KB
  of 6 KB unused.
- One web desktop start/stop cycle left the largest block at 47 KB instead of 59 KB (free down
  2.2 KB). It did not recover on later app closes. Worth a look under finding 4.

The "before" column comes from earlier sessions in a different state, so read it as a rough
comparison, not a controlled one.

## How the audit was done

- Scanned every `ui_*.cpp`, `web_*.cpp` and `hal_interface.cpp` for unbalanced create/free pairs
  (timers, tasks, heap, queues, files) and read each file the scan flagged.
- Mapped every `app_t` to the resource list it declares and to the hardware its file touches.
- Searched for radio starts, scans and task creation outside the lifecycle blocks.

Line numbers are from the tree at the time of writing and will drift.

## What is in good shape

- **Bluetooth start** has one entry point: `NimBLEDevice::init` is called only in `ble_guard.cpp`.
- **Wi-Fi web tools** all go through `tools_wifi_claim` (sniffer, airspace, presence, evil portal,
  deauth, beacon spam, setup mode).
- **NFC** has a single owner (`owner_claim`) shared by watch apps and the web desktop.
- **LoRa**: the web tool gives the radio up when a watch radio app opens (`lora_second`).
- **Heap hygiene**: the scan found almost no unchecked allocations (two in the unused grid menu,
  one in the I2S test) and no leaked timers in the files it flagged; the apparent mismatches were
  shared delete helpers.

## Findings

Ordered by how likely they are to cost memory or crash the watch.

### 1. Walkie brings Wi-Fi up outside the Wi-Fi manager — high

`ui_walkie.cpp` is registered on the watch (`ui_main.cpp`, "Walkie") with **no resource list**.

- `setup_espnow()` calls `WiFi.mode(WIFI_STA)` itself (`ui_walkie.cpp:282`). The Wi-Fi gate does
  not know the radio is on, so the Wi-Fi switch, the pause for Bluetooth and "off unless still
  needed" are all bypassed.
- Teardown calls `esp_now_deinit()` but never turns the radio back off, so the roughly 21 KB of
  internal RAM Wi-Fi costs stays held after the app closes if Wi-Fi was off before.
- `vTaskDelete(s_tx_task)` / `vTaskDelete(s_rx_task)` (`ui_walkie.cpp:733-734`) kill the audio
  tasks from outside. A task killed while it holds a lock or is inside an I2S call leaves that
  lock held. These are the only two external task kills in the factory code.

### 2. Web worker tasks are unbounded, and the fallback runs on the wrong stack — high

`web_plat_spawn()` (`web_transport_esp.cpp:579`) creates a 12 KB internal-RAM task per call, from
ten call sites, with no limit on how many run at once.

- Two overlapping requests cost 24 KB of the about 27 KB that is free.
- When the task cannot be created, the job runs inline: `fn(arg)` on the caller's stack. From an
  HTTP handler that is the `httpd` task with a 6 KB stack (`WEB_ESP_STACK_SIZE`), running a job
  sized for 12 KB. That is a stack overflow waiting for the moment memory is short.

### 3. Wi-Fi scans have no RAM guard outside setup mode — medium

`web_provision.cpp` documents that `WiFi.scanNetworks()` aborts the chip when internal RAM is
short, and guards it. The other two scan starts do not:

- `hw_set_wifi_scan()` (`hal_interface.cpp:3324`), used by the watch's own Wi-Fi page;
- `web_hw_wifi_scan()` (`web_tools_hw.cpp:671`), used by the web desktop.

The handoff notes a station scan is lighter than the setup-mode one, so this may be fine in
practice; it has not been measured.

### 4. Nothing checks that an app gave its memory back — medium

`ram_watch_app_closed()` logs the change since open and stops there. A leak shows only if someone
reads the log. There is no threshold, no counter and no on-screen sign, so leaks accumulate until
Bluetooth is refused.

### 5. Apps that use hardware declare no resources — medium

The lease covers Bluetooth, Wi-Fi and NFC apps. Everything else has `resources == NULL`:

| App | Uses | Consequence |
|---|---|---|
| Walkie | Wi-Fi/ESP-NOW, audio, two tasks | finding 1 |
| NES | two tasks, audio | cleanup is the app's own; nothing verifies it |
| Recorder, Microphone, I2S test | audio capture, tasks | no arbitration with the music player or the web recorder beyond what each call does |
| LoRaWAN | radio, GPS, a join task | radio not arbitrated by the lease |
| Radio, LoRa Hub, CC1101, nRF24 | sub-GHz / 2.4 GHz radios | rely on the web tool polling once a second to let go |
| Bad USB, MAX30102 | a task each | same as NES |

None of these is a known bug. The gap is that the launcher cannot release, list or force-stop what
it was never told about, which is also what the activity manager needs.

### 6. Paw Mouse starts Bluetooth off the UI thread and never stops it — latent

`ui_paw_mouse.cpp` is not registered today (commented out in `ui_main.cpp`). If it is enabled as
written: no resource list, `ble_stack_begin()` called from a worker task, no `ble_stack_end()`,
and Wi-Fi is not paused first, so it would start Bluetooth in the state that crashed before.

### 7. GNSS power is never switched — low (battery, not RAM)

`POWER_GPS` exists (`src/core/LilyGoTypedef.h`) but the factory code never calls
`powerControl(POWER_GPS, ...)`; only NFC and the SI4735 are switched. The loop also feeds the GNSS
parser all the time. Worth confirming whether the receiver stays powered with no GNSS app open.

### 8. Fixed costs carried all the time — known, listed for completeness

From the handoff, unchanged: loop task stack 30 KB, audio player stack 16 KB (resident, idle until
music plays), `LilyGoNfc` 9.9 KB static, `lv_global` 4.7 KB (about 4 KB is the shadow cache).

## Plan

Each step is small enough to build and verify on its own. Steps 1 to 4 need no device to write,
but every one needs the watch to confirm.

### Step 1: put Walkie under the lease

- Give `ui_walkie_main` a resource list: Wi-Fi through the gate (so the radio is counted and
  turned off when nobody needs it) plus a resource that owns its two tasks.
- Replace the external `vTaskDelete` with a stop request the tasks see and exit on, then wait for
  them (the pattern `worker_state.h` already provides).
- Decide the ESP-NOW question the handoff left open: does a Bluetooth pause cut the Walkie link.

Done when: opening and closing Walkie with Wi-Fi off leaves internal RAM within a few hundred
bytes of where it started, and the Wi-Fi tile is correct throughout.

### Step 2: bound the web workers

- Cap concurrent workers (one, or two if a measured case needs it). Further requests answer
  "busy" instead of spawning.
- Remove the inline fallback, or make it refuse: a job must never run on the `httpd` stack.
- Once the device gives the high-water mark (`tasks` in `/api/monitor`), trim the 12 KB.

Done when: firing the same tool request repeatedly never creates a second worker, and with task
creation forced to fail the request returns an error and the watch stays up.

### Step 3: guard every Wi-Fi scan

- Move the free/largest check from `web_provision.cpp` into one small function and call it from
  `hw_set_wifi_scan()` and `web_hw_wifi_scan()`.
- Tune the floors from a device reading of what a station scan costs.

Done when: with internal RAM held artificially low, both scans refuse with a message.

### Step 4: make leaks visible

- `ram_watch` keeps a per-app "not returned" figure and a running total since boot.
- Above a threshold (start at 1 KB) log a warning line and expose it in `/api/monitor`.
- Feed it into the activity manager's rows when that exists.

Done when: a test app that skips a free shows up by name with the amount.

### Step 5: declare resources for the remaining hardware apps

One app at a time, same pattern as step 1: tasks owned by a resource, audio capture and the
sub-GHz radios claimed by name. Order by risk: NES, Recorder/Microphone, LoRaWAN, then the radio
tools. This is the groundwork for "Force stop" in the activity manager.

### Step 6: Paw Mouse, only if it is going to be enabled

Give it `bluetooth_app_resources`, start the stack on the UI thread through the lease, drop its
own `ble_stack_begin` call.

### Step 7: GNSS power

Confirm on the watch whether the receiver draws power with no GNSS app open. If it does, switch
`POWER_GPS` from a resource held by the GNSS, Track Logger, LoRaWAN and wardrive users.

## Order against the other memory work

1. Measure the build that has `PSRAM_MALLOC_THRESHOLD` (already applied) to get new baseline
   numbers.
2. Steps 1 to 3 above: they remove ways to lose memory or crash that do not depend on the numbers.
3. Activity manager step 1 (read-only list): from then on the watch shows what takes the most.
4. Steps 4 and 5 above, alongside activity manager steps 2 and 3.
5. Stack trimming and the Bluetooth block reservation, sized from the measurements.

## What this audit did not cover

- The library under `src/` beyond the display and input paths.
- SD and flash file handles in depth (the scan found none left open, but did not trace error
  paths).
- Behaviour across light sleep.
- Anything that needs a running watch: real costs, fragmentation over time, stack high-water
  marks.
