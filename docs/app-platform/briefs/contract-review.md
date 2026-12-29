# Contract review after the two pilots

Written on 2026-12-26 for milestone 3. Read, not run: nothing was built, tested or tried on the watch for this review.
The results of the soak run were not read (that folder holds passwords).

- Plan and code: `feat/app-platform` 6d1302f. Pilot 1, QR Code: merged there.
- Pilot 2, BLE Scanner: `unit/ble-scanner` 1a18d65, not merged. Marked **P2** below.
- Exclusive mode: `unit/exclusive-mode` feefd89, in progress. Marked **EX** below.
- Paths are relative to `examples/factory/`. "Plan" is `docs/next-step-sd-apps-and-memory.md`, with line numbers of 6d1302f.

**The answer in short.** The contract holds: both apps close properly, are tested alone and look as before. It is made for
apps that are only there while they are open, and several of the next apps are not like that. Two gaps would be copied into
every app if M4 started now: nothing says where a thing lives that goes on after closing, and nothing says how to wait for a
task that needs the lock of the card and the sound chip, which the UI thread holds meanwhile. The rest is missing parts in `core/` and `ui_kit/`, and rules that are too heavy for a small app.

## 1. What the pilots cost, and where they bent the contract

### Cost, counted

| | Old | New, without tests | Tests | Beside it |
|---|---|---|---|---|
| QR Code | 1 file, 364 lines | 15 files, 663 lines: 1.8 × | 8 files, 669 lines, after P2 moved its stand-ins to `ui_kit/` | – |
| BLE Scanner | 1 file, 1,287 lines, and about 70 in `web_tool_scan.cpp` | 47 files, 2,574 lines: 1.9 × | 23 files, 2,561 lines | two services: 14 files with 909 lines, tests 1,004 |

- **The second look is the largest single cost.** The screen for boards other than the watch is 216 of 373 `ui/` lines in QR
  Code and 415 of 1,009 in BLE Scanner (`board_screen.*` 176, `device_table.*` 239). Nobody here can try it on hardware.
- **Sensible for BLE Scanner**: a radio, a desktop half, and a scanner that the old app, the desktop and Sentinel took from each other. **Too much for a small app** if copied:
  Vibration is 110 lines today, of which 15 are the watch's page; Help has 81, the Stopwatch about 190.
- Flash and static RAM of pilot 2 are not known yet; the watch and pager builds are open.

**Smallest allowed form** (exact wording: change 5). `<id>_app.cpp`, `ui/` with one screen, and one LVGL test that closes it from
each state. Nothing else is required. My estimate for Vibration in this form is 4 files and 120 to 160 lines, plus the
second look if it stays; that is a guess, not a measurement.

### Bends, workarounds, repeated code

| # | What | Evidence | Belongs in | Change |
|---|---|---|---|---|
| 1 | The desktop's scan is a static object in the app's `web/`, because it must be there without the app. The contract forbids static state | P2 `apps/ble-scanner/web/ble_scan_routes.cpp:25-30` | a service | 1 |
| 2 | A second static object, for a store that holds nothing | P2 `apps/ble-scanner/infrastructure/this_watch.cpp:30` | nowhere: `application/` may call `kept_until_restart` itself | 1 |
| 3 | Screen and routes do not share `application/` code: one uses `Scanner`, the other `DesktopScan`. They do share the service, and that is what matters | P2 `application/scanner.h`, `application/desktop_scan.h` | wording | 1 |
| 4 | The route names other apps by id to find out who has Bluetooth | P2 `ble_scan_routes.cpp:20` | the part knows its holder | later |
| 5 | The list of resources is declared again by hand, because no header with it may be included | P2 `ble_scanner_app.cpp:17-18`; the same in `shell/old_apps/security_apps.cpp:17`, `wireless_apps.cpp:17` | `core/lifecycle/`, public service headers | 3 |
| 6 | About 30 lines per app only to leave it out of a build | `qr_code_app.cpp:18-47`, P2 `ble_scanner_app.cpp:20-53`; the old apps have a helper, `shell/old_apps/old_app.h` | `core/app/` | 6 |
| 7 | An owner for an LVGL timer, written three times; one for an object, once | `apps/sample/ui/sample_screen.h:48`, `apps/monitor/ui/memory_page.cpp:107`, P2 `ui/scanner_controls.h:45`; `apps/qr-code/ui/editor_screen.h:20` | `ui_kit/` | 4 |
| 8 | A clock as function pointer, and its real version in the app | P2 `application/scanner.h:31`, `infrastructure/this_watch.cpp:22` | `core/time/` | 6 |
| 9 | A timed wait that does not jump when the time is set: `steady_wait.h`. The compiler's `wait_for()` uses the system clock (`condition_variable:67, :143` of GCC 8.4) | P2 `services/bluetooth_scan/steady_wait.h`. The fault is still in `apps/sample/application/background_work.cpp:13, :62`, `core/lifecycle/ui_job_queue.cpp:31`, EX `core/lifecycle/pausable_work.cpp:12, :14`, `core/lifecycle/recallable_part.cpp:23` | `core/time/` | 6 |
| 10 | Declared buffers are cast to `FoundDevice *`, a type with default values, and never constructed | P2 `ble_scanner_app.cpp:36-37` | `core/app/` | 6 |
| 11 | Sub-page: no notice when the person swipes it away. Pilot 2 went round it with LVGL subjects | P2 `ui/detail_rows.*`; `ui_push_page()` in `ui_watch_pages.cpp:83` tells nobody | `ui_kit/` | 4 |
| 12 | A page opened from a callback cannot use `ui_made()`, because callbacks must not throw, so nothing checks it | P2 `ui/watch_screen.cpp:69-71, :81` | `ui_kit/` | 4 |
| 13 | Error colour, small-screen test, caption and note labels, "set the text only if it changed", "is something pressed" | `editor_screen.cpp:10, :38`, `code_card.cpp:16-18`; P2 `ui/look.cpp:25, :31-55`, `ui/device_picker.cpp` | `ui_kit/` | 4 |
| 14 | Screen tests run on stand-ins, because the real cards and pages are in `ui_tools.cpp` (2,036 lines) and `ui_watch_pages.cpp` (1,463) | P2 `ui_kit/tests/lvgl/plain_widgets.cpp`, 140 lines | `ui_kit/` | 4 |
| 15 | Folder `ble-scanner`, id `ble-scan`; the id is written a second time in the app | P2 `this_watch.cpp:9` | rule and check | 7 |
| 16 | One app has a namespace, the other none (`CodeCard`, `PickerScreen`, `Position`, `this_watch()` are global) | P2 `namespace ble_scanner`; `apps/qr-code/` | rule and check | 7 |
| 17 | The agents had to touch more files than the contract allows | see change 8 | wording | 8 |

## 2. What the next apps need

| Need | Who (brief) | Recommendation |
|---|---|---|
| A web route that outlives the app | BLE Scanner; later the desktop's microphone, LoRa, sensors | The object lives in a service, the route is a client. Change 1. Pilot 2 may be merged with its static object as the one named exception |
| Timers and alarms that go on after closing, and wake the watch | `group-clock.md` 1 to 3 | `services/clock/`, ring page in `shell/`. The app is only a view of the service. Change 1 |
| Light sleep | `group-clock.md` 2.5; `ui_watch_shell.cpp:354` | The shell asks `services/clock` for the next wake-up. No general registry until a second service needs one |
| Work that cannot be stopped: a LoRaWAN join | `lorawan.md`, `group-radio.md` 1 | The service holds the radio itself and gives it back when its work ends. Changes 1 and 2. What the person sees is question 7 |
| Several apps on one domain | Stopwatch, Timer, Alarm; Recorder and Mic | The rules live in the service, because they work while the app is closed. An app keeps only the texts of its screen |
| Sound | `recorder.md`, `group-radio.md` 1 | `services/microphone/` before Mic, a small `services/speaker/` before Recorder. Owners come from EX `core/lifecycle/watch_parts.h`. Not needed in M4 |
| Sensors with one owner | `motion-sensor.md` 6 | Not one owner but counted users: a subscription as object, off when the last one is destroyed. `services/motion/` |
| Background work of an app | Recorder, SD Card's test, MAX30102, LoRaWAN | `services/background_task/`. The sample's `BackgroundWork` must not be copied as it is, see below |
| Settings that survive a restart | Vibration, Alarm, Timer, LoRa Hub | One table that says where what is kept. Change 1 |
| Screen stays on | `display-test.md`; also Music Eyes, NFC, message boxes | A counted object. Today it is one flag: a message box that closes lets the screen go dark under another app (`ui_msg.cpp:20, :31, :100`) |
| Buttons | `display-test.md:64` | Add the BOOT button and the kind of press, and call it from the shell. Change 9, built on 2026-12-29 |
| The list of installed apps | `help.md:47-49` | `const AppRegistry &` in `AppContext`. Change 9 |
| Leaving the watch: power off, restart, ship mode | `power.md` | The shell closes the app, shows the last screen, then acts. `services/power/` for the act. The last screen exists three times today |
| Opening another app | nobody: `ui_launch_app` is only called by shell and web | Leave it unbuilt |

**Background work: why the sample is not a pattern yet.** Three faults, all read in the code:
1. *Stack.* It starts a `std::thread` without a stack size (`background_work.cpp:46`). On the watch that is 2,048 bytes
   (`CONFIG_PTHREAD_TASK_STACK_SIZE_DEFAULT` in the core's `sdkconfig.h:643`), and nothing in the firmware sets another. The old
   apps use 4,096 to 10,240 (plan, line 557). The sample only runs in the simulator, so it never showed.
2. *Clock.* Its waits use the system clock (row 9 above).
3. *Board lock.* The UI thread holds the board lock for every round of its loop (EX `services/board/board_lock.h:3-5`, `factory.ino:52, :237`),
   so also while an app is destroyed. Other threads take it for each access to the card or the sound chip. A destructor that waits
   for such a task runs into its limit as soon as the task wants the lock, and the task is left behind. Neither pilot could show it,
   because no task of theirs takes the lock. EX met it with the player task and has the cure (`core/lifecycle/lock_break.h`, used in
   `services/audio/esp/audio_pause_esp.cpp:18`). The contract does not mention it, and an app may not include `board_lock.h`.
   The LoRa radio has a lock of its own, `lockSPI()` (`src/LilyGoWatchUltra.cpp:1417`); LoRaWAN holds it for a whole join
   (`ui_lorawan.cpp:864-876`), so nobody may wait for it without a limit on the UI thread.

## 3. Closing, buffers, need, the 64 KB reserve

| | As specified? | Evidence |
|---|---|---|
| Closing | **Yes**, in both | Host tests per state in P2 `tests/scanner_closing_test.cpp`; `closes_properly<Screen>()` with 20 rounds in P2 `ui_kit/tests/lvgl/app_on_page.h`; 20 rounds in the simulator. Pilot 1 found a real fault of the contract, a focus event that reached a destroyed app; corrected |
| Closing within a time | **Not specified** | P2 `bluetooth_scan.h:82-84` may take 5 s on the UI thread; Recorder today about 5 s too. "Only with a time limit" says no number. The watchdog restarts after 20 s |
| Declared buffers | **Yes**, in one pilot | BLE Scanner: 2 × 5,952 bytes in PSRAM. QR Code has none. `Internal` is used by no real app |
| Declared need | **Not tried** | Both leave it 0; only the sample uses it. The agent's reason is good: a guessed minimum refuses an app that opens today |
| 64 KB reserve, 64 KB room | **Only in tests** | Sample, host tests, random input on simulated PSRAM. Not on the watch |
| `BackHandler`, `ThemeListener`, `PowerListener`, `WholeScreen`, `AppCloser` | **Not tried** by a real app | Only the sample. `ButtonHandler` was never called and was taken out on 2026-12-28; change 9 brings another one |
| A throw when memory is used up | **Does not hold yet** | `build()` may throw, but without memory for the exception itself the firmware ends. The reserve for exceptions is not built (status file, "Next", item 6) |

The interfaces nobody has used are not wrong for that, but M4 should prove them early: Display Test uses three of them, LoRa Hub the back key, Mic the theme, Sensor
the dark screen.

**Hard to test:** memory after closing (the process grows by about 400 KB whatever the app does, so the test counts LVGL's and the
program's blocks, on macOS only); the simulator has no Bluetooth scanner, microphone, LoRa radio or GNSS; `esp/` halves are only compiled;
a time jump cannot be produced on the Mac; widgets are stand-ins (row 14).
Recommendation: every service that stands for hardware gets a simulated half that can deliver data, fail and be late. Without it an app's
test in the simulator only shows its error text.

## 4. Rules that are unclear, contradict each other, or are not checked

### Contradictions and gaps in the text

| # | Rule | Problem | Change |
|---|---|---|---|
| a | "No mutable global or static state in apps" (287) and "Shared logic moves to a service only when a second app really needs it" (269) | A thing of one app that outlives it is allowed nowhere. Pilot 2 fell into this gap | 1 |
| b | "The watch screen and the web routes of one app use the same `application/` code" (272) | Wrong where both do different things with one part | 1 |
| c | "waits for its own tasks only with a time limit" (207) | No number, nothing about the board lock, nothing about work that cannot be stopped | 2 |
| d | `lifecycle/` is planned below `core/` (235), but is still a folder of its own; EX now has both | Apps cannot include a resource, see row 5 | 3 |
| e | `services/<context>/ esp/ sim/` (240) | In use are `esp/`, `sim/` and `hal/` | 3 |
| f | "An agent may change `apps/<id>/`, its line in `app_list.cpp`, and delete the old file. Nothing else" (332) | Both pilots needed four or more other files; `app_list.cpp` needed no change | 8 |
| g | Table of boundaries (258-267) | Narrower than the check: `web/` may include `core/` and `domain/`, `infrastructure/` the old hardware layer. `web/` may not include a service, which change 1 needs | 12 |
| h | "`<context>.h`, the only header others may include" (239) | The check lets one service include any file of another (`architecture_layers.py`, rule `services`). In EX nine files outside `services/board/` include `board_lock.h`, which is not that header | 3, 12 |
| i | "Everything taken is returned by a destructor … Add small wrappers in `core/` and `ui_kit/`" (283) | The wrappers do not exist, so each app writes its own | 4, 6 |
| j | "Allocation can fail: handle it" (285) and "LVGL callbacks do not throw" (206) | Nothing says how a page is built from a callback | 4 |
| k | `PowerListener` (150) | Nothing says what an app does with a dark screen. LVGL's timers go on | 11 |
| l | `apps/<id>/` (241) | Folder and id may differ, and nothing notices. `run_app_tests.sh <id>` takes the folder | 7 |

### What `check_architecture.py` could check

I tried the first eight as search patterns on 1a18d65. They report only what is listed here, so the start costs few exceptions.

| Check | Found today |
|---|---|
| Changeable static object or variable in `apps/`, outside `tests/`, also inside a function | 2, both in `apps/ble-scanner/` |
| A timed wait in a file that includes `<condition_variable>` itself or through its own header, except `core/time/steady_wait.h` | `background_work.cpp` 2, `ui_job_queue.cpp` 1; on EX two files more |
| `lv_timer_create` in `apps/`: only through the owner in `ui_kit/` | 3 |
| `extern const app_resource_t` in `apps/` | 1 |
| Folder = id, and one namespace, the id with `_` | folder: `ble-scanner`; namespace: `qr-code`, `sample` |
| `std::thread`, `xTaskCreate` in `apps/`: only through `services/background_task` | the sample |
| A clock in `domain/` or `application/`: `time()`, `millis()`, `lv_tick_get()`, `…_clock::now()` | none |
| A service including another service's inner header | EX `background_scans.cpp` (`board_lock.h`) |
| An app with `ui/` has a test in `tests/lvgl/` that uses `closes_properly` | not tried |
| Every `*_threads_test.cpp` runs under the thread sanitizer. Now the script names them (`run_lifecycle_host_test.sh:56-65`) | not tried |

Limit: a search pattern misses an object at file level without the word `static`. Reading the symbols of the object files
(`nm`, sections for changeable data) finds these too; that is better, and can come later.

## 5. The changes, with exact wording

In order of weight. "Replace" and "Add" are about the plan, with its line numbers.

### Change 1. What goes on while the app is closed

Replace line 287:

> - No mutable global or static state in apps, in none of their folders, `web/` included.

Replace the second sentence of lines 269-270:

> To open one, it asks the shell by id. Logic moves to a service only when a second app really needs it, or when it has to go on
> while the app is closed.

Replace line 272:

> - The watch screen and the web routes of one app use the same `application/` code. Where they do different things with one
>   part, they share the service that owns the part, so they cannot take it from each other.

Add after line 222, as a new section:

> ### What goes on while the app is closed
>
> An app exists only while it is open. What runs, counts, rings or is asked for by the desktop without it belongs to a
> **service**, also when only one app uses it: a running stopwatch, the alarms, a LoRaWAN join, a scan for the desktop.
>
> - The service has the only object, behind a function such as `bluetooth_scanner()`, and the rules for it. The screen and the
>   web routes are two clients of it. Neither owns it, and closing the app does not end it unless the app asks for that.
> - A service whose work goes on after closing holds the radio or other part **itself**, and gives it back when the work has
>   ended. Until then an app that wants the part is refused with the usual notice.
> - What must appear over every app, such as a ringing alarm, is a page of the shell that asks the service.
> - The shell asks `services/clock` when the watch has to wake up next.
>
> | What is kept | Where |
> |---|---|
> | Nothing after closing | In the app |
> | Small choices until the restart, plain data up to 64 bytes | `services/kept_until_restart`, called from `application/`, or from the screen where there is none |
> | A setting that survives a restart | The settings of today (`settings.json`, `compass.json`, Preferences), behind an interface of `application/` or of the service. Names and form of what is stored do not change |
> | Something that runs | The object of a service |

For pilot 2: merge it as it is, with `DesktopScan` as the one named exception, and move that object to `services/bluetooth_scan/` in the
unit that builds change 6. The store that holds nothing goes: `application/` calls `kept_until_restart` itself.

### Change 2. Waiting while closing

Replace line 207:

>    - The destructor does not throw. Closing normally takes less than 0.5 s, and never more than 5 s, also when the hardware
>      does not answer. The shell logs each closing over 0.5 s with the app's name.
>    - It waits for its own tasks only through `services/background_task`. The UI thread holds the board lock while an app opens,
>      answers or closes; a task that uses the card or the sound chip needs that lock too, so a plain wait in the destructor
>      would run into its limit. `BackgroundTask` gives the lock back while it waits.
>    - A task that has the board lock touches neither LVGL nor an object of the app.
>    - Work that cannot end in this time belongs to a service.

### Change 3. Resources an app can include

The move of `lifecycle/` is done (2026-12-26). It was: do this as units, not only as text: move `lifecycle/` below `core/`, and its `platform/` and `resources/` to `services/`. Move
`services/board/board_lock.h` to `services/board_lock/board_lock.h`.

Replace lines 235 and 239-240:

> ```
>     lifecycle/          resources, one owner for each part, pauses, jobs for the UI thread
>     time/               clock, elapsed time, waits that do not jump
>   …
>     <context>.h         the public interface, the only header others may include; also names the resource of its part
>     esp/  sim/  hal/    watch version, simulator version, version for both on hal_interface.h
> ```

Add after line 274:

> - An app writes its own list of resources in `<id>_app.cpp`, from the public headers of services:
>   `static constexpr const app_resource_t *RESOURCES[] = { &bluetooth_resource, nullptr };`. It never declares one of another file with
>   `extern`. What it pauses comes first.

### Change 4. Parts of `ui_kit/`

One unit. The real code moves out of `ui_tools.cpp` and `ui_watch_pages.cpp`, so that screen tests use it in place of stand-ins.

- `sub_page.h`, `owned.h` (`OwnedTimer`, `OwnedObject`), `labels.h` (caption, note, set the text only if it changed),
  colours for error and danger (secondary text and the caption font come with pilot 2's `theme.h`), small-screen test, "is something pressed".
- From the briefs: action pill, icon pill, round button, toast, message box, wheels, level row, tappable info row, digit cells, hold
  with its hint.
- **Hold to confirm must refuse without memory.** Today it then acts on a plain tap (`ui_kit/hold_to_confirm.cpp:156-157`): power off, delete.
- `ui_kit` may not include a service, but pills and hold vibrate: a function pointer `ui_kit/feedback.h`, set by the shell.

Add to rule 5 after line 210:

>    - Its sub-pages are `SubPage` objects (`ui_kit/sub_page.h`), members of its screen. It never keeps the content of
>      a page it opened with `ui_push_page()`.
>    - A callback that builds widgets does it inside `SubPage::open()`, or `ui_try_build(parent, build)` for a part of a page. Both catch a refused
>      allocation, remove what the build had added, and say "Not enough memory" to the person.

The interface I propose:

```cpp
class SubPage {                                     // UI thread only
public:
    typedef std::function<void(lv_obj_t *content)> Build;
    SubPage() = default;
    explicit SubPage(std::function<void()> left);   // called once, when the person or close() has left the page
    ~SubPage();                                     // the app is closing: `left` is not called any more
    bool open(lv_obj_t *from, const char *title, const Build &build);   // false: no memory, nothing is left of it
    void close();                                   // does nothing when it is not open
    lv_obj_t *content() const;                      // nullptr from the moment the page begins to slide away
};
```

### Change 5. The smallest allowed app

Replace lines 252-254:

> **A small app is small.** Required are `<id>_app.cpp`, `ui/` with one screen, and a test in `tests/lvgl/` that closes it from every state it
> has. Everything else needs a reason:
>
> | Folder | Only when |
> |---|---|
> | `domain/` | there is a rule or a text to calculate, not just to show |
> | `application/` | there is a state that is more than its widgets, or the screen and the web use the same steps |
> | `infrastructure/` | it needs something from outside that no service offers |
> | `web/` | it has routes |
>
> Without `application/` the screen uses the public headers of services itself; `create()` hands it the service by reference, so a test can
> give it another one. An app of about 100 lines should stay below 200 without its tests. When an app grows to more than twice
> its old size, its report says why. The desktop side of an app stays in `web/apps/<id>/`, because it ships on the card.
>
> The screen owns the app's other objects. What comes from outside is handed over in `create()` as a struct of references. The
> timer that calls the app is its last member, so it stops first.

### Change 6. Parts of `core/` and one service

| Part | What it is | Replaces |
|---|---|---|
| `core/app/app_code.h` | `AppCode { create, icon, is_available }`, `in_this_build(…)`, `LEFT_OUT` | about 30 lines in every `<id>_app.cpp` |
| `core/app/typed_buffer.h` | makes objects in a declared buffer; its size and its place come from one description | casts and a size matched by hand |
| `core/time/clock.h` | `typedef uint32_t (*Clock)()`, milliseconds since the start | a copy in each app |
| `core/time/steady_wait.h` | from pilot 2, used in all places of row 9 | `wait_for()` |
| `core/time/elapsed_time.h` | today `core/memory/stopwatch.h`, renamed: the app Stopwatch needs the name | – |
| `services/background_task/` | `BackgroundTask(name, stack_bytes, stop_limit)`: stop sign, limit, board lock given back, result dropped when late. From the sample's `BackgroundWork`; `esp/` sets name and stack | the sample's copy |

Add after line 283:

> - Time comes from a `Clock` (`core/time/clock.h`) that is handed in. `domain/` and `application/` never read a clock. A timed wait uses
>   `steady_wait()`: `wait_for()` of this compiler jumps when the time of the watch is set.
> - A task is a `BackgroundTask` with a name and a stack size. A `std::thread` gets 2,048 bytes on the watch.
> - Objects in a declared buffer are made with `core/app/typed_buffer.h`, never by a cast.

### Change 7. Names

Add after line 250:

> The folder is the id, and everything in it is in a namespace with that name, `-` written as `_`: `apps/ble-scan/`, `namespace ble_scan`. The id is
> written once, in the description.

Rename `apps/ble-scanner/` right after its merge and put QR Code into a namespace. The id cannot change: saved orders have it.
An app that stores something gets its id from one constant in its own header.

### Change 8. What an agent may touch

Replace lines 332 and 335-336:

> - **One agent, one app.** It may change:
>   - `apps/<id>/`, and delete the app's old files;
>   - its lines in `shell/old_apps/<group>_apps.cpp`, `shell/tests/app_table.h`, `tools/architecture_exceptions.txt` (only fewer),
>     `docs/testing-coverage-map.md` and `ui_define.h`;
>   - its routes in `web_tools.cpp`, if it has any;
>   - **a new service that its brief names**, in a commit before the app. It first only wraps today's functions, and other users stay as they are.
> - It does not change the contract, an existing service, `ui_kit/` or `core/`. If something is missing, it stops and reports what and why. The
>   coordinator adds it in a separate commit.
> - The shared lists make small conflicts. The coordinator solves them and merges one app at a time.

Add to "Done means" (339): "files and lines, old and new, are reported".

### Change 9. Additions to the interfaces

`installed` goes in with change 6, because each test that makes an `AppContext` has to change with it, and there are few now. The rest is needed by
Display Test and Power, so before the third wave. The `AppButton` and `ButtonHandler` of then, which nobody used, were taken out on
2026-12-28; the unit for Display Test built these on 2026-12-29. `installed` is there, and Help is the first to need it. How buttons behave in detail
is in `docs/next-step-sd-apps-and-memory.md`, "Behaviour".

```cpp
struct AppContext { const AppMemory &memory; AppCloser &closer; const AppRegistry &installed; };   // installed: to show, not to open

enum class AppButton : uint8_t { Power, Boot };                 // nothing in the firmware reports a crown
enum class ButtonPress : uint8_t { Click, DoubleClick, LongPress };
class ButtonHandler { public: virtual bool handle_button(AppButton button, ButtonPress press) = 0; … };
```

> The shell takes button events from the hardware's thread and passes them on on the UI thread. An event from before the app
> was open is not passed on. A long press of Power always opens the power menu; the app does not hear of it.
>
> An app that needs the screen lit holds a `ScreenStaysOn` object (`services/display/`). It is counted: the screen may go dark when the last
> one is gone.
>
> An app that ends or restarts the watch asks the shell. The shell closes the app first, then shows the last screen, then acts.

### Change 10. Declared need

Add to item 2 of step 2, after "0 is not checked":

> What to declare: the stacks of the app's own tasks and its `Internal` buffers. The sum is `min_free_internal`, the largest one
> `min_largest_internal`. An app with neither leaves both at 0. Nobody guesses a margin: a higher number comes only from a measurement on the
> watch, with the date beside it.

### Change 11. Dark screen

Add after line 172:

> - **With a dark screen an app goes on.** Measuring, recording, scanning and sending continue. What only refreshes a picture stops in `screen_off()`
>   and is brought up to date in `screen_on()`. An app without such a timer does not implement `PowerListener`.

### Change 12. Table of boundaries

Replace these lines of the table (261-265), and adapt `architecture_layers.py` where it differs:

> | Code in | May include | Never |
> |---|---|---|
> | `apps/<id>/infrastructure` | Its application and domain, `core/`, public service headers, hardware libraries, `hal_interface.h` until a service has its part | LVGL, its own `ui/` |
> | `apps/<id>/ui` | Its application and domain, `ui_kit/`, `core/app`, `core/time`, LVGL; public service headers if the app has no `application/` | Hardware libraries, `web_*`, the shell |
> | `apps/<id>/web` | Its application and domain, `core/`, public service headers, the web server's public header | LVGL, its own `ui/` |
> | `services/` | `core/`, public headers of other services, hardware libraries | Any app, the shell, LVGL |

### Change 13. Checks

Build the table of section 4 into `check_architecture.py`, together with change 6. Without them, each reviewer looks for the same things by hand in every app.

## 6. Before M4, and what can wait

| Before the first wave | Before the wave that needs it | Can wait |
|---|---|---|
| The text of all changes, one commit | Change 9, buttons and lit screen: before Display Test | A registry for wake-up times |
| Merge pilot 2, then exclusive mode | Exception reserve (status, "Next" 6), tried on the watch: before Mic and Recorder | Opening another app by id |
| Change 3: move of `lifecycle/` | `services/microphone`, `services/speaker`, `services/lora_radio`: M5 | Who holds a part, asked by routes instead of naming apps (row 4) |
| Changes 4 and 6, with 13 and `installed` of change 9 | Simulated microphone and LoRa radio: M5 | A list of web routes that needs no edit in `web_tools.cpp` |
| Change 7: the two renames | Real numbers for change 10, from the soak run | `nm` instead of a search pattern for static state |
| `services/haptics`, `services/clock`, ring page | | Solo boot |
| Question 1 answered, or both looks stay | | Dead code: `ui_sensor_logger.cpp` (403 lines), `ui_radio.cpp`, `ui_audio.cpp`; check, then delete |

**Two points for the merge of pilot 2 and exclusive mode.** Exclusive mode changes the Bluetooth half of `web_tool_scan.cpp`, which pilot 2 moved to
`apps/ble-scanner/web/ble_scan_routes.cpp`. Merge pilot 2 first, because it is in review and the text of exclusive mode waits for it ("Open until
`unit/ble-scanner` is merged"). Exclusive mode then has to carry over: the question whether scans are paused, and taking the shared scanner over in
place of refusing the app for up to 15 s.

## 7. Order for M4

M4 is group 2 of the plan: nine apps. Compass, Thermal, MAX30102 and INA219 stay on the adapter: none of them is in the build or the list of this
watch. Recorder, Mic, LoRa Hub and LoRaWAN are M5.

### Preparation

| Step | Units | At the same time? |
|---|---|---|
| A | 1. Merge pilot 2. 2. Merge exclusive mode. 3. Text of the contract and the two renames. 4. Move `lifecycle/` (83 files name the folder) | No: one after the other, and step 4 with no other branch open |
| B | **B1** changes 6 and 13. **B2** change 4. **B3** `services/haptics`, `services/clock`, ring page in `shell/` | Yes, three agents |
| Beside B | The missing "before" pictures, with `baseline/program` | Coordinator |

Files of B, so that none is shared:
- B1: `core/`, `shell/app_host.*` for `installed`, `services/background_task/`, `apps/sample/` without `ui/`, the two `<id>_app.cpp`, `apps/ble-scan/application|infrastructure|web`, `services/bluetooth_scan/`, `tools/`
- B2: `ui_kit/`, `ui_tools.cpp`, `ui_watch_pages.cpp`, and `ui/` of the pilots, of `apps/sample/` and `apps/monitor/`
- B3: `services/haptics/`, `services/clock/`, new files in `shell/`, `ui_watch_clock.cpp`, `ui_watch_shell.cpp`, the haptics in `hal_interface.cpp`. It cuts `ui_watch_clock.cpp` into one file per
  app, on the new service, with today's behaviour. So the three clock apps share no file later.

### First wave: Vibration, Sensor, Stopwatch

| App | New | Old file it deletes | Description leaves | Needs from B | What it proves |
|---|---|---|---|---|---|
| **Vibration** | `apps/vibration/` | `ui_vibration.cpp` | `hardware_test_apps.cpp` | haptics; action pill, level row | The smallest form. Setting that survives |
| **Sensor** | `apps/motion-sensor/`, `services/motion/` | `ui_sensor.cpp` | `sensor_apps.cpp` | caption, colours | A new service by the app's agent, counted users, dark screen |
| **Stopwatch** | `apps/stopwatch/` | its part of `ui_watch_clock.cpp` | `clock_apps.cpp` | `services/clock`; digit cells, round button | A thing that runs while the app is closed |

They share no source file, only the lists of change 8. Vibration and Sensor can start as soon as B1, B2 and haptics are merged; only Stopwatch waits for the
clock. **After this wave, look once at size, closing and review findings before the next one starts.** If Vibration does not stay below about
200 lines, change 5 is wrong and should be corrected then.

### After it

| Wave | Apps | Shared, so merge one after the other |
|---|---|---|
| 2 | **Timer**, **Alarm**, **SD Card** (with a new `services/storage/` around today's functions) | Timer and Alarm: lines in `clock_apps.cpp` |
| 3 | **Display Test** (after change 9), **Help**, **Power** (with `services/power/`; needs the real watch for the check of the hold) | Help and Power: lines in `tool_apps.cpp` |
| M5 | `services/microphone` → Mic → Recorder. Beside it LoRa Hub, steps 0 to 7 of `group-radio.md`. LoRaWAN last | `media_apps.cpp`, `radio_apps.cpp` |

A free agent in wave 3 can start LoRa Hub's steps 0 to 2; they touch nothing of M4.

## 8. Questions for the user

Only what a person sees. **Until one is answered, today's behaviour stays.** The others in the briefs can be asked with their wave.

Before the first wave:
1. **Other boards' look.** Many apps have a second screen for the pager and other T-Watches. It was about 40 to 60 % of the screen code in both pilots, and
   nobody here can try it. May these boards get the watch's screen where an app is rewritten? Recommended: yes for small apps, if it works in their simulator
   with keys and encoder. Their look changes.
2. **Vibration:** should "Play" also vibrate when vibration is switched off in Settings? Recommended: yes, the person asked for it.
3. **Sensor:** "--" until the first value and a message when the sensor is missing, in place of 0.0? Recommended: yes.

Before `services/clock` is built, because its rules depend on them:
4. **An alarm whose minute has passed**, asleep or because the clock was set: ring late, up to 10 minutes? Recommended: yes, except when a person sets the clock.
5. **Timer and alarm at the same time:** one ring page after the other? And after 60 s without an answer a notice "Alarm 07:30 missed"? Recommended: both.
6. **Snooze:** show it on the Alarm page, and let the person cancel it? Recommended: yes. Stopwatch and timer are lost at a restart, as today; keep that for now.

Later, but good to know early:
7. **LoRaWAN:** may the app close at once during a join, with the radio busy for some seconds more? Recommended: yes. Today closing is refused.
8. **Power:** hold for Sleep too, and warn during an update or a recording? Recommended: both.
9. **SD Card:** a loader during mount and test, and the free space? Recommended: both.
10. **Before-pictures** of LoRaWAN, Recorder and Mic from the watch, and may LoRa Hub send real packets for them? They need a yes, not a recommendation.
11. **Steps:** the daily count probably never starts again at midnight (`hal_interface.cpp:4710, :4730`; read in the code, not seen). A small unit now? Recommended: yes, after a look
    at the watch.

Open in the status file and not repeated here: which apps should pause services, and whether BLE Scanner's options survive a restart.

**Answered by the user on 2026-12-26: questions 1 to 6, all as recommended** (docs/app-platform-status.md, "Decided by the user").
