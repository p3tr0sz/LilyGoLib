# Activity manager: design

> Paths are those of the time it was written. `lifecycle/` is now in `core/lifecycle/` and `services/`, its
> tests are in the `tests/` folders there.

Status: **design only, nothing implemented** (written 2026-12-23).
Related: `app-lifecycle-design.md`, `app-lifecycle-handoff.md` (Memory headroom roadmap).

## Why

Internal RAM is the hard limit on the watch. With Wi-Fi and the web desktop up, about 27 KB is
free and about 17 KB is contiguous; Bluetooth needs about 37 KB to start and reboots the watch
when it runs short (`ble_guard.cpp`). Today there is no way to see, on the watch or the desktop,
*what* is holding that memory, and no way to give it back short of closing things by hand or
rebooting.

The activity manager answers two questions:

1. What is running and what does each thing cost?
2. Can I stop it and get the memory back?

It is also the measuring tool for the rest of the memory work: it shows what takes the most.

## Goals

- One list of everything that holds resources, sorted by internal RAM.
- System totals: internal free, largest free block, lowest since boot, PSRAM free.
- Stop a thing from the list and see what came back.
- Make uncovered cases visible (an "Unattributed" row), not hidden.
- Work on the watch (an app) and in the web desktop (an API).

## Non-goals

- Exact per-app heap accounting. The precompiled Arduino core has per-task heap tracking, heap
  tracing and run-time stats all switched off (`CONFIG_HEAP_TASK_TRACKING`,
  `CONFIG_HEAP_TRACING_OFF`, `CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS`,
  `CONFIG_FREERTOS_USE_TRACE_FACILITY`). Changing that needs a core rebuild.
- CPU share per task, for the same reason.
- A true "kill". There is no process isolation: an app's allocations are not separable from the
  rest of the heap, and deleting a task does not free what it allocated. See "Actions".

## What is listed

| Kind | Examples | Source that already exists |
|---|---|---|
| Open app | BLE Scanner, Music | `lifecycle/open_app_lease.h` (the one open app and what it holds), `lifecycle/ram_watch.h` (RAM at open, delta at close) |
| Radio | Wi-Fi, Bluetooth, NFC, LoRa | the resources in `lifecycle/resources/` (gates, counters, owner claims) |
| Service | web desktop, automation, wardrive, sentinel, presence, sniffer, audio worker | the web tool table in `web_tools.cpp` (each `web_tool_t` has `stop`), `lifecycle/worker_state.h` workers |
| Task | `loopTask`, `httpd`, `web_desktop`, `app/play`, `fido2` | `web_hw_task_stacks` in `web_tools_hw.cpp` (stack never used, per task) |
| Unattributed | everything nobody claimed | internal used minus the sum of the rows above |

**Unattributed is the safety net.** Anything the design misses lands there. A large or growing
number is the signal to instrument something else; it is shown, never dropped.

## How usage is measured

Each row reports up to three numbers: internal RAM, PSRAM, stack. `-1` means unknown and is shown
as a dash.

1. **Cost on start (radios, services).** Wrap a resource's `acquire` to read `internal_ram_now()`
   (`lifecycle/memory_probe.h`) before and after, and keep the difference. Bluetooth then reports
   its real cost from the device (expected about 37 KB). Reset to zero on `release`.
2. **Delta since open (the open app).** `ram_watch` already records RAM at open. Expose
   "free now minus free at open". This is approximate: anything else that allocates while the app
   is open is counted against it. Label it "since open".
3. **Owner-tagged LVGL memory.** `lv_malloc_core` / `lv_realloc_core` / `lv_free_core` are ours
   (`src/display/LV_Helper_v9.cpp`). Count bytes against the current owner (the open app, or
   "shell" when none). This is exact for UI memory and lives in PSRAM. It needs the block size at
   free time: use `heap_caps_get_allocated_size(p)` on the watch, `malloc_size` / a size prefix
   on the simulator.
4. **Stack.** Task rows show stack size and never-used stack from `uxTaskGetStackHighWaterMark`,
   as `/api/monitor` does today.

Later, optional: tag all `malloc`/`new` the same way with linker wrapping
(`-Wl,--wrap=malloc,--wrap=free,...`). Not in the first three steps; the Unattributed row tells
us whether it is worth it.

## Actions

Three levels, each stronger and less safe than the one before.

1. **Close.** Runs the path the thing already has:
   - open app: its back handler, which ends in `menu_show()` (the one way out of every app);
   - web tool: its `stop`;
   - radio: its switch (a saved want, so it stays off);
   - worker: ask it to exit idle.

   Safe. This is the default button.
2. **Force stop.** For an app whose own cleanup hangs or leaks. The manager:
   - returns the lease unconditionally (`open_app_lease_return()`), which gives back radios, NFC,
     audio;
   - deletes the app's screen subtree and its owner-tagged LVGL timers;
   - deletes tasks the app registered (see "Open questions");
   - reads RAM before and after and shows the difference.

   It reclaims what was registered. Memory the app allocated privately and never registered stays
   lost; the row says so ("12 KB not returned").
3. **Restart watch.** The only true kill. Offered when force stop did not return the memory.
   The reason goes into the existing boot crash report (`reset` in `/api/monitor`) so it is shown
   after boot.

Things that cannot be stopped (the loop task, the shell, `lv_global`) have no button.

## The contract

One small struct per thing, composed the same way as `app_resource_t`. No flags that switch
behaviour; a thing that cannot be stopped has `stop == NULL`.

```c
/* lifecycle/activity.h */
typedef enum { ACTIVITY_APP, ACTIVITY_RADIO, ACTIVITY_SERVICE, ACTIVITY_TASK } activity_kind_t;

typedef struct {
    int32_t internal;   /* bytes of internal RAM, -1 unknown */
    int32_t psram;      /* bytes of PSRAM, -1 unknown */
    int32_t stack;      /* bytes of task stack, -1 none */
} activity_usage_t;

typedef struct {
    const char *name;                       /* "Wardrive", as the watch shows it */
    activity_kind_t kind;
    bool (*running)(void);                  /* listed only while true */
    void (*usage)(activity_usage_t *out);
    void (*stop)(void);                     /* graceful; NULL: cannot be stopped */
} activity_t;

/* All activities this board has, NULL-terminated. UI thread only. */
const activity_t *const *activity_list(void);
```

Suggested files, each small:

| File | Holds |
|---|---|
| `lifecycle/activity.h` | the types above |
| `lifecycle/activity_list.cpp` | the table for this board, and the Unattributed sum |
| `lifecycle/activity_open_app.cpp` | the open app's row (lease + `ram_watch`) |
| `lifecycle/activity_radios.cpp` | Wi-Fi, Bluetooth, NFC rows, with cost-on-start |
| `lifecycle/measured_resource.cpp/.h` | the acquire wrapper that records cost on start |
| `lifecycle/activity_force_stop.cpp` | level 2 |
| `web_tool_activity.cpp` | the API |
| `ui_activity.cpp` | the watch app |

### Changes to existing contracts

- `web_tool_t` (`web_tools.h`) has `stop` but no way to ask whether a tool is doing anything.
  Add `bool (*running)(void)` (may be NULL: never listed) and a display name. 27 tools are
  declared; only the ones with state need it (sniffer, airspace, sentinel, presence, evilportal,
  deauthflood, beaconspam, lora, link, nfc, recorder, audio, gnss, sensors, automation, wardrive).
- `ram_watch` needs a getter for "RAM at open" (today it only logs).
- `lv_malloc_core` and friends gain the owner counter.

All of it runs on the UI thread, as `acquire`/`release` do. Web routes go through `tools_on_ui`.

## Where it appears

### Watch: Activity app

- Header: internal free / largest / lowest since boot as a bar, PSRAM free under it.
- List sorted by internal RAM, largest first: name, kind, internal KB, PSRAM KB.
- Tap a row: detail with what it holds (resource names from the lease), "Close", and
  "Force stop" behind a confirmation.
- Refresh once a second while visible; nothing runs while it is closed.
- It can replace the memory part of the existing Monitor app (`ui_monitor.cpp`).

### Web desktop

```
GET  /api/activity
  { "mem": { "internal_free", "internal_largest", "internal_min", "psram_free" },
    "items": [ { "id", "name", "kind", "internal", "psram", "stack", "stoppable" } ],
    "unattributed": 12345 }

POST /api/activity/stop   { "id": "...", "force": false }
  { "ok": true, "returned_internal": 21504 }
```

Add `activity` to `/api/caps`. Mirror it in `tools/web_mock_device.mjs`.

### On refusal

When a start is refused for memory (`ble_guard` today: "Not enough memory for Bluetooth"), offer
"Free up memory": the top stoppable rows and what each would return. This ties the manager to the
place the user actually hits the limit.

## Build order

### Step 1: see it (read-only, plus Close)

- Registry, totals, open app row, radio rows, task rows, Unattributed.
- Close for the open app, web tools and radios.
- `/api/activity`, the watch app, the mock device.

Done when: host tests cover the list and the Unattributed arithmetic with fakes (as the other
`tools/lifecycle_test_*.cpp` do); the simulator shows the list and Close returns to the launcher;
on the watch, the rows plus Unattributed add up to internal used.

### Step 2: measure it

- `measured_resource` cost-on-start for Bluetooth, Wi-Fi, NFC, audio.
- Owner-tagged LVGL memory.

Done when: on the watch, Bluetooth shows roughly the 37 KB measured in the handoff, and an app's
LVGL bytes return to zero after it closes.

### Step 3: reclaim it

- Force stop and its before/after report.
- "Free up memory" on refusal.
- Restart with the reason recorded.

Done when: a test app that deliberately skips its cleanup can be force stopped and its leased
resources come back; the unreturned amount is reported.

## Open questions

- **Tasks an app creates.** Force stop can only delete tasks it knows about. Either apps register
  them (a `resource` that owns a task, which fits the lease) or force stop leaves them and says so.
  The lease route is preferred: it also fixes ordinary leaks.
- **LVGL timers.** Owner tagging needs the owner stored on the timer; `lv_timer_t` has `user_data`
  in use by apps. A side table keyed by timer pointer avoids touching it.
- **Web tools with no `running()`.** Listed as "unknown" or left out? Proposal: left out, their
  memory shows in Unattributed.
- **Concurrent deltas.** "Since open" is polluted by the web desktop serving requests. Acceptable
  for a first version if labelled; owner tagging (step 2) is the fix where it matters.

## What needs the watch

The simulator has no FreeRTOS tasks and no real internal heap, so it reports fakes. These can only
be judged on hardware:

- whether the rows are close to the truth and how big Unattributed is;
- cost-on-start numbers;
- that force stop actually returns memory;
- the cost of the manager itself (target: under 1 KB internal static, nothing allocated while the
  app is closed).

## Related memory work, not part of this design

- `PSRAM_MALLOC_THRESHOLD` (`psram_static.h`): small allocations to PSRAM. Applied, unmeasured.
- Reserving a contiguous internal block for the Bluetooth controller (hold at boot, release just
  before `NimBLEDevice::init`). Not implemented; needs free internal RAM above about 45 KB with
  Wi-Fi up first.
- Trimming the 30 KB loop task stack from its measured high-water mark.

The activity manager's step 1 gives the numbers all three of these need.
