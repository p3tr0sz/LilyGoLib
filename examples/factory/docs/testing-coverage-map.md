# Testing coverage map — what can be tested without the watch

The factory firmware has ~70 screen apps and ~40 web tools. "Test the watch" is really three
separate problems; mixing them is what makes it feel impossible. Sort every module into one of three
tiers and you know *how* to cover it — and which slice only a physical T-Watch can confirm.

The three planes (see [web-dev.md](web-dev.md) and the dual-plane loop):

- **Mock plane** — `node tools/web_mock_device.mjs --dev --port 8285` + `node tools/web_api_test.mjs --url
  http://localhost:8285 --dev-pin`.
  Fast, deterministic, no firmware build. Hardware is stubbed; everything *around* it is real.
- **Sim plane** — `emulator_watch_ultra` (real `ui_*.cpp` + LVGL + task scheduler, fake hardware).
  Run the same `web_api_test.mjs --url http://localhost:8080 --dev-pin` against it.
- **Hardware plane** — the physical watch. The only plane with real radios and sensors.

The key mental shift: you are **not** testing "does Bluetooth / LoRa / the heart-rate sensor work" —
that is the chip vendor's job. You are testing *your state machine, JSON contract and UI* around a
driver that the sim stubs. That part is fully knowable from the code.

---

## Tier A — Contract-testable on mock + sim (no hardware needed)

Every module with a `web_tool_*.cpp` API handler. The handler (~150 lines) is the spec: endpoints,
state, events. **All of these already have checks in `tools/web_api_test.mjs`** — every advertised
cap is exercised. Add a module here = add a cap + mock stub + a `caps.includes(...)` block.

| Cap / area | Tool file | What the contract test proves (hardware-independent) |
|---|---|---|
| `wifi.scan`, `ble.scan` | `web_tool_scan.cpp`, `services/wifi/`, `apps/ble-scan/web/` | POST starts a task → 202; 2nd POST joins (no restart); result event shape + sorted-by-RSSI; GET keeps result; a scan that fails, finds nothing or is ended by an app says which (mock; Wi-Fi in the simulator too) |
| `wardrive` | `web_tool_wardrive.cpp` | start/stop gating; logs networks w/ GNSS fix; dedupe by BSSID |
| `wifi.sniffer` | `web_tool_sniffer.cpp` | capture lifecycle; PCAP written; `max_bytes` stop reason |
| `evil.portal.*` | `web_tool_evilportal.cpp` | template catalog, path-traversal fails closed, clone state machine, PSK verify |
| `deauth.*`, `beacon.*` | `web_tool_deauthflood.cpp`, `web_tool_beaconspam.cpp` | target scan, per-target health counters, campaign state |
| `airspace`, `sentinel`, `presence.*` | `web_tool_airspace/sentinel/presence.cpp` | detector feeds via dev hooks; CSI calibration; alarm zones* |
| `nfc.*` | `web_tool_nfc.cpp` | scan seconds validation; `nfc.state`/`nfc.tag` events; busy gating; sim: the scan holds the NFC resource, an NFC app opening ends it, a refused resource answers 503 with the reason |
| `lora.rx` | `web_tool_lora.cpp` | send/receive loop (mock echoes `ack: <text>`) |
| `link.espnow` | `web_tool_link.cpp` | enable/peers/transfer; incoming-file event |
| `usb.hid` | `web_tool_hid.cpp` | host-availability gating; type/script line counters |
| `sensors.imu`, `gnss.fix` | `web_tool_sensors.cpp` | reading shape + event stream |
| `audio.play`, `recorder` | `web_tool_audio.cpp`, `web_tool_recorder.cpp` | playback/record state; file written |
| `fido2` | `web_tool_fido2.cpp` | never fakes registration when transport off; stable cred index |
| `totp` | `web_tool_totp.cpp` | code generation / secret storage contract |
| `ota` | `web_tool_ota.cpp`, `services/firmware_update/` | host tests: which slot starts after a restart, for every way an upload, a commit or a roll-back can end; API: 409 without an upload, refused commit answers 500 and does not restart, slots change places after a commit. Only on the watch: `esp/firmware_slots_esp.cpp` |
| `monitor`, `notify`, `x.scr` (automation), script | `web_tool_system/automation/script.cpp` | uptime/mem shape incl. per-task stack headroom (`tasks[]`) and the console log mirrored to `<sd>/log/session.log` (`web_log_sd.cpp`, survives a crash reboot); rule engine match/fire; sh-DSL exit status |

\* The presence **Faro frame-counter / alarm-zone** checks and a few evilportal/link checks are
**known-flaky** (async-settle races, shift between runs) — not regressions. Restart the mock between
full runs. See the `web-testing-gotchas` memory.

**This is where ~80% of bugs live** (state machines, JSON shape, UI wiring) and they're caught in seconds.

### App resource lifecycle ([app-lifecycle-plan.md](app-lifecycle-plan.md))
- **Host (pure blocks, seconds):** `tools/run_lifecycle_host_test.sh` builds every `core/lifecycle/*.cpp`
  with its `core/lifecycle/tests/*_test.cpp` under ASan/UBSan — counter, chain, lease, scope, lock
  (an 8-thread race on a shared counter), refusal switch, RAM log. It also builds the other `tests/` folders of
  `core/`, `services/` and `apps/` (next section). `tools/run_checks.sh` runs it with every other check that needs no
  firmware build. Only changed files are compiled again (`tools/build_host_program.py`); that no change is missed is
  checked by `tools/build_host_program_test.py`, on a small program in a temporary folder. For one app alone:
  `tools/run_app_tests.sh <id>`.
- **Simulator (`web_api_test.mjs` "app lifecycle", sim only — the mock has no watch apps):**
  `POST /api/_dev/launch` opens an app as a tap does, the `/api/input` back swipe closes it, and
  `GET /api/_dev/resources` shows what the open app's lease holds and the holders of each shared
  resource; `POST /api/_dev/refuse` makes the next acquire fail (the app stays closed, the refusal
  is logged). Covers light apps, BLE Scanner, Sentinel, the web BLE scan sharing the stack, busy
  refusals by the names the watch shows.
  `POST /api/_dev/pauses` opens the sample app so that it pauses services: the web desktop really leaves the network then,
  and the test reads in the log what happened meanwhile (`web_api_test_quiet_app.mjs`). `web_api_test_wifi_apps.mjs` does it with
  WiFi and WiFi Analyzer, which pause the background scans, and `wifi_apps_screen_test.mjs` looks whether they still list networks.
  **Caveat (2026-11-30):** `closeApp()` drives the back-swipe via `/api/input`; in a **headless SDL
  session** (cloud) the LVGL gesture detector doesn't fire, so the swipe never closes the app and
  this whole block fails as one cascade (~36). It's environmental, not a regression — needs a
  visible/driven SDL window (a real desktop). See the `web-testing-gotchas` memory.
- **Only the watch:** the real RAM each resource takes and gives back (the `open`/`close` and
  `ble:` lines in `GET /api/logs` or on serial), NimBLE init/deinit cycles, BLE HID pairing.

### Buttons of an open app (`services/buttons/`, `core/app/button_queue.h`, `shell/app_host.*`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** the order of the presses, a full queue, a reader and a writer also under the thread sanitizer;
  what an app does not hear: presses from before it was open, while it closes, in the dark, and a long press of Power.
- **LVGL (`tools/run_lvgl_host_test.sh`):** a real app gets a press; the press that lights a dark display does not reach it, whichever of
  the look at the display and the queue comes first; no timer runs for buttons.
- **Under a cover (`shell/cover.*`):** `shell/tests/app_host_covered_test.cpp` has when a press is for nobody, `shell/tests/lvgl/buttons_under_cover_test.cpp`
  each page over an app, a toast, which is none, and that a press lights the dark display under each. **Not tested:** that the approval of a passkey
  says that it waits (`fido2_device.cpp`), which only a watch with `twatch_ultra_fido` does.
- **Simulator:** `POST /api/_dev/button`; `tools/dark_app_test.mjs` presses it over Display Test, lit and dark. Unlike the watch it
  loses a press in the first half second after waking: its black screen (`shell/sim_black_screen.cpp`) lies on the top layer, where covers do.
- **Only the watch:** what the hardware takes for a click, a double click and a long press.

### Memory tracking and notifications (`core/memory/`, `services/memory/`, `services/notifications/`, `apps/monitor/`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** the ring of failed allocations and the notification list, both
  also under the thread sanitizer; whose a failure is when apps open, close or are refused; what each app leaves behind;
  history times across sleep and the 49-day wrap of the clock; the log file (full, cut off, card gone); the low-memory
  notice, told once and repeated until it was shown; JSON of the report; the soak run and its own results.
  `core/memory/tests/allocation_control.h` refuses every `new` and measures the peak, so the tests also show that nothing
  allocates without asking for room first and that each piece of work stays within what it asked for.
- **Scripts (seconds, `node --test`, in `run_checks.sh`):** `tools/soak_test.mjs` on a watch that is away, answers in part,
  is busy or restarts; the memory part of the API test on a watch that does something wrong.
- **Simulator (`web_api_test_memory.mjs`, part of `web_api_test.mjs`):** `POST /api/_dev/memory` sets the free RAM and
  makes an allocation fail; a leak of 1 KB in the ledger, the notice waiting for another message and letting the display go dark, a short soak run. The
  mock has only the report.
- **Only the watch:** the hook that sees real failures, memory really used up, the history after light sleep, the FAT file
  system of the log, and what an app really leaves behind (`tools/soak_test.mjs`, hours, `-D LILYGO_DISP_PERF` build).

### Vibrating (`services/haptics/`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** which effect each meaning has, the range 1 to 117, switched off, muted, without a
  motor, before the settings are read, an effect that cannot be saved, and no second write of the same one. Tasks that play while
  an effect is chosen, also under the thread sanitizer.
- **Simulator:** it prints `[haptics] effect <n>` on its output for each vibration. Saving fails when `config/settings.json.tmp` in its flash folder is a folder.
  Read it with `watch.printed()` of `tools/fresh_watch.mjs`. The way to `settings.json` and the switch in Settings are tested with the app below.
- **Only the watch:** how the effects feel, and that an alarm vibrates after it woke the watch.

### Vibration, the app (`apps/vibration/`)
- **LVGL (`tools/run_app_tests.sh vibration`):** each control: an effect is tried at every step, felt once and saved once at the end; "Play"; the first and the
  last effect; the message when an effect is not saved; closed from every state, also while an effect moves and when the screen could not be built.
- **Simulator (`apps/vibration/tests/vibration_screen_test.mjs <simulator binary> <port>`):** what vibrates and what `settings.json` holds, also after a
  restart, with the file refused, with vibration off in Settings and with the display off; back leaves the page of the effect
  before the app; the simulator quits with that page open.
- **Not tested:** the T-Watch S3 and the pager, which have the same screen; it was looked at in their simulators.

### Display Test, the app (`apps/display-test/`)
- **Host and LVGL (`tools/run_app_tests.sh display-test`):** all 13 pictures at every point of every size of display, as numbers and as LVGL draws
  them; both screens by finger, encoder, keys and button; how long the name shows, also around the dark; the display stays lit;
  closed from every state, and when the screen could not be built.
- **Simulator (`apps/display-test/tests/display_test_screen_test.mjs <simulator binary> <port>`):** the app in the shell: the button, a message
  over it that leaves the display lit, the button under a message, the power menu and the low battery page, every way out,
  20 rounds without a timer left. It does not quit the simulator with the app open: that ends in an abort for every app that
  has a timer (Stopwatch, Steps, Sensor, Timer, Display Test), an older fault of the simulator alone.
- **Other than before it was an app of its own:** a message over it no longer lets the display go dark. The button does nothing while a message or
  a page of the shell lies over it, nor in the half second after; under a message it changed the picture before. On the pager Backspace leaves the
  app, and the encoder has one more stop, the way back in the title of the page.
- **Only the watch:** the colors of the panel, how a click and a long press of the real button feel, and that BOOT approves a passkey without changing
  the picture (`twatch_ultra_fido`).

### Stopwatch, the app (`apps/stopwatch/`)
- **Host and LVGL (`tools/run_app_tests.sh stopwatch`):** the time of a lap in words; what each button does in each state; times up to
  100 hours and beyond 49 days; 30 laps, one too many, and one without memory for its row; that nothing is refreshed while the
  stopwatch stands or the app was told that the display is off, and that the time is right as soon as it is told that it is
  on; opened over a stopwatch that runs, and closed from every state.
- **Simulator:** `app_screenshots.mjs` has only the page at zero, as a time that runs is never the same twice.
- **Only the watch:** the vibrations, and the time after light sleep.

### Timer, the app (`apps/timer/`)
- **Host and LVGL (`tools/run_app_tests.sh timer`):** the words on a round button for each set of units; what is left, rounded up; which lengths are
  remembered; every button in every state; the wheels, with nothing picked and with a preset; the recent lengths up to a fourth, one that is
  not saved and new ones without memory; that nothing is refreshed while the timer stands or in the dark, and that the page is right at
  once with the light; opened over a timer in every state, and closed from each, also with the wheels open.
- **Simulator (`apps/timer/tests/timer_screen_test.mjs <simulator binary> <port>`):** it rings over its page and while the app is closed; the
  order of the recent lengths in `settings.json` on flash and card, a file that cannot be written and a damaged one; a restart. macOS only.
  `app_screenshots.mjs` has only the idle page without recent lengths.
- **Only the watch:** the vibrations, and that it rings out of light sleep.

### Alarm, the app (`apps/alarm/`)
- **Host and LVGL (`tools/run_app_tests.sh alarm`):** the words for repeat and time, minutes rounded up; what each change does to the alarm and to
  its snooze, saved or not; every control of the pages, and that switch, page and list say what holds; an alarm that rings once and is off
  then on the open list, page and Repeat page; the snoozed alarm: its minutes, its button, a finger beside it or one that scrolls, each way
  through its page; nothing is read in the dark or drawn while nothing changes, and it is right at once with the light; closed from every
  state; pages without memory.
- **Simulator (`apps/alarm/tests/alarm_screen_test.mjs <simulator binary> <port>`):** with the real service: the slots and their order in
  `settings.json`, also of older firmware, damaged, or one that cannot be written; it rings over its list, over its page and while the app is
  closed; silent when it is off or deleted; every way to end a snooze, and that it rings otherwise; opened from the corners of the face, also
  from one saved as "Clock Tools". About seven minutes, macOS only.
- **Only the watch:** the vibrations, and that it rings out of light sleep.

### Motion sensor (`services/motion/`, `apps/motion-sensor/`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** who counts as a user, also before the sensor is ready or after it refused; it is
  off after the last one; old values are not shown again; the age across the wrap of the clock; the angles of a watch that stands upright.
- **With LVGL's own events (`tools/run_lvgl_host_test.sh`):** "--", the numbers, the ball at the edge, the message without a sensor, the dark
  screen, and that the sensor is given back from every state, also when the screen was built only half.
- **Simulator:** the sensor lies at 0, 0, 0. `TWATCH_SIM_MOTION=30,-20,180` holds it otherwise, `missing` takes it away, `silent` lets it measure
  nothing. It prints `[motion] on` and `[motion] off` on its output. `apps/motion-sensor/tests/motion_sensor_screen_test.mjs` looks at six
  positions and closes the app 20 times.
- **Only the watch:** the values themselves, the first seconds after a start, a chip that refuses.

### SD card (`services/storage/`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** the order of the speeds; mounting in steps, left after any of them, with the card taken
  out or mounted by others between two; which card the web server mounts by itself, and that it waits for a mount in steps; the speed test on
  a full card, with every call that can fail, in no time and left at any moment; its file in a real folder, beside a person's files of the same
  names, after a cut of the power, and when between two steps the card was mounted past the service or another one was put in; the
  free space from the count that is stored on a FAT16 or FAT32 card, and none from a count that is damaged or missing; a pin that is
  read wrong once, for as long as one fault of the bus lasts, or twice with nobody looking in between, which does not unmount a card,
  that nobody asks the card for anything until the second look, and that the loop takes this one when nobody else does, without
  waiting for a bus that another task has (`shared_card_threads_test.cpp`, also under the thread sanitizer).
- **Simulator (`web_api_test_sd_card.mjs`, a part of `web_api_test.mjs`):** a card that a person unmounted, takes out, puts in, and one that does
  not mount, with what the desktop is told. `POST /api/_dev/sd` puts in a card with faults (`web-api.md`).
- **Only the watch:** `esp/`: the pin that sees the card, how long one speed takes with a card that does not answer, the clock of the bus that
  the driver really uses, what a full card answers, how long the sectors with the stored count take, and the second look at the pin.

### SD Card, the app (`apps/sd-card/`)
- **Host and LVGL (`tools/run_app_tests.sh sd-card`):** the numbers in words; one thing at a time, a test stopped, both left after
  any step; what is told of a card that is not known, was taken out or may be gone; results only of what was measured, and only of
  the card that is in; that a page is drawn before each step that holds the thread, also on a busy watch, and that a mount waits
  for the finger to be lifted; that a press counts only for what the button said when it began, wherever in the last step of a test
  it ends; that nothing moves and nothing can be tapped while it mounts; the focus of the encoder when rows and buttons come and go,
  and that it stays where a person turned it; that a mount and a test go on in the dark and are not drawn there; closed from
  every state.
- **Simulator (`apps/sd-card/tests/sd_card_screen_test.mjs <simulator binary> <port> [<folder for pictures>]`, about two minutes):** cards
  with faults, mounted, tested, stopped, taken out and left in the middle, with the file of the test on the card and what the desktop
  can do afterwards. Not on the S3, which has no slot.
- **Only the watch:** how long a speed takes that a card does not answer to, a swipe during it, the results of a real card, a full one,
  and one with many files in its root.

### Files of the web tools on the card (`services/locked_files/`, `services/one_time_codes/`)
- **Host:** the two services; `tools/run_web_files_host_test.sh`: accounts, rules, scripts and Wardrive's CSV on a full card, with a
  file that cannot be read, and with a slow browser. `tools/web_card_lock_test.py` looks for an access to the card without the lock.
- **Simulator:** `tools/authenticator_screen_test.mjs <simulator binary> <port> [<folder for pictures>]`: an account deleted on the
  watch, and one that is not, which it says.
- **Watch only:** a card taken out while a web tool uses it.

### Counting steps (`services/steps/`, `shell/steps_settings.*`)

- **Host:** `services/steps/tests/`: midnight, steps read late, a clock that is set or not known, which of the last seven days are kept,
  also in 2,000 random lives with wrong dates against a diary, restarts, damaged files and those of older firmware, the switch, a sensor that refuses or starts again, the queue after a sleep, and when the count is written.
- **Real LVGL:** `shell/tests/lvgl/steps_settings_test.cpp`: the switch, also when it cannot be saved.
- **Simulator:** starts at 0; `walk_steps` of `POST /api/_dev/parts` walks, `GET /api/sensors` tells the count.
  `tools/steps_screen_test.mjs <simulator binary> <port>`: the update, two days, a restart, the switch and the corners.
  `tools/face_corners_test.mjs <simulator binary> <port>`: a tap on the corner for steps or calories opens Steps, on the battery Power
  and on the date Alarm; on a watch without Steps (`tools/sim_without_app.cpp`) it does nothing. A long press opens the
  list of what the corner can show.
  `tools/steps_saved_at_the_end_test.mjs <simulator binary> <port>` (about two minutes): Power off, Sleep and Restart from Power and
  from the power menu, a restart and new firmware from the desktop.
- **Watch only:** `esp/`: the sensor's times, how large its queue is and how long it takes to read after a night, and the battery. The log
  (`GET /api/logs`) has a line `steps: queue read in …` after a sleep with steps from more than 10 minutes ago, or when reading took 50 ms.

### Steps, the app (`apps/steps/`)
- **Host and LVGL (`tools/run_app_tests.sh steps`):** the names of the days, the scale of the bars; a full week, days on which nobody
  counted, no step yet, numbers of seven digits, no date, a sensor that is not ready; that it follows within a second, not in the
  dark, and is right at once with the light; the button that switches the counter on, also when that is not saved; closed from every state.
- **Simulator (`apps/steps/tests/steps_screen_test.mjs <simulator binary> <port> [<folder for pictures>]`, about a minute, with pictures
  two and a half):** a week from `steps.json`, steps and midnight while it is open, a clock set back, what the file has afterwards,
  and the button with `settings.json`.
- **Only the watch:** the real sensor, as for the counter above.

### Help, the app (`apps/help/`)
- **LVGL (`tools/run_app_tests.sh help`):** each app of the registry once, in its order, with its own words, also long ones and as many as a
  registry holds; not an app that the watch has not; the cards follow the theme; a finger gets to the last one; closed from every state. With any
  amount of memory, and with each label refused in turn, there are only whole cards and words that say when some are missing.
- **Simulator (`apps/help/tests/help_screen_test.mjs <simulator binary> <port> [<folder for pictures>]`, a minute and a half):** the real
  list to its end, back, and the page without room for a card.

### What the watch does around an app (`shell/watch_stage.*`)
- **With LVGL's own events (`tools/run_lvgl_host_test.sh`):** `shell/tests/lvgl/watch_stage_test.cpp` has the stage under `AppHost`, with LVGL's
  tiles, groups and timers: the order in which everything is asked for when an app opens, closes, is refused or throws; which tile is seen, whose
  keys are heard and which timers rest; a dark display, a locked screen, another app that opens while the open one closes, another thread.
- **In no test:** `wiring/app_host_wiring.cpp`, which hands the stage the display, the theme, the messages and the launcher of the board. A wrong
  one shows in the simulators, in every script that opens an app.

### The display that goes dark over an app (`shell/dark_*`, `shell/lit_while_shown.*`, `services/display/`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** who keeps the display lit, in any order; the order of what happens when it goes dark
  and when it is lit: the app is told and drawn before the backlight comes; a touch, a message, a level chosen in the dark, two at once.
- **With LVGL's own events (`tools/run_lvgl_host_test.sh`):** no touch, hold, drag, key or turn of the encoder reaches what is below in the
  dark, nor when the finger was down before; two pointers; the ring page and a message above the cover; without memory; an app that closes or
  throws when it is told; a widget that keeps the display lit, and the page of USB Disk, which no simulator has.
- **Simulator (`tools/dark_app_test.mjs <simulator binary> <port>`, about 25 minutes, most of it waiting; a scene can be run alone):**
  - `dark_touch_scenes.mjs`: a stopwatch that runs in the dark; the desktop's switch and brightness; a tap on the dark face; the display put
    out while a finger pulls the list, the shade, its slider or a page; a drag over an app of the face; the button over Display Test; a deep
    sleep that fails. A row of the app list half dragged, and one whose drag starts to the right: `app_list_drag_test.mjs`.
  - `dark_level_scenes.mjs`: brightness 0 from the desktop, the shade and an older `settings.json`, also after sleep: lit at level 10.
  - `dark_lit_scenes.mjs`: message, power menu, alarm, also one that nobody hears; an app closed in the dark; each app and page that stays
    lit, left by the back swipe, closed from outside, or refused; the server switched off and on; the setup from a phone; a Wi-Fi tag; that the
    timeout starts when nothing keeps the display lit any more.
  - `dark_alone_scenes.mjs`: a watch without a desktop: sleep, also after a message, both clocks of the lock screen, and what
    ends them.
  - `GET /api/_dev/display` says what the backlight does, `POST /api/_dev/button` presses the button.
- **Only the watch:** how well level 10 can be read; the fade of up to 1.3 s, in which the UI thread stands still; the two buttons; light sleep
  after a dark face; PN532; USB Disk with a computer.

### Stopwatch, timer, alarms and what rings (`services/clock/`, `shell/ring_page.*`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** on a watch whose milliseconds and RTC the test moves
  (`services/clock/tests/fake_clock_parts.h`): alarms by day, over the end of a month and a year, late after sleep up to 10 minutes,
  a clock set forward and back by a person and by the network, put right by a few seconds after a ring, an RTC that gives a
  wrong time once, two in one minute, timer, snooze and alarm in the same tick, a ring
  nobody answers, the wrap of the milliseconds, how often the RTC is read, an RTC and a store that refuse, damaged saved alarms,
  and when the watch must wake up. Over a restart: late up to 10 minutes, never twice, damaged minutes and those missing in a
  file of older firmware, a full flash or a single writing that fails, how often the file is written, a clock that is not set, ahead or
  behind until Network Time comes (a "Once" alarm that rang too early by it comes on again). A "Once" alarm that was missed: told once, also
  over restarts and while a message is open, and taken back when the clock was wrong. `restarts_against_a_model_test.cpp` mixes all of it
  at random, `crash_in_the_store_test.cpp` crashes before and after a writing.
- **With LVGL's own events (`tools/run_lvgl_host_test.sh`):** the ring page over an app that opens and closes below it, Stop and Snooze,
  the next page after the first, the notices and their words on another day.
- **Simulator:** `tools/run_still_sim.sh`, then `POST /api/time` onto the minute of an alarm rings it. A clock that Settings sets counts as a
  person, `/api/time` does not. A timer counts real time there. `tools/missed_alarm_restart_test.mjs <simulator binary> <port>`: an alarm
  whose minute passes while the simulator is off, a missed one, and what `settings.json` holds. `tools/alarm_file_and_notice_test.mjs`, the
  same way: flash and card, a later slot, the id of the notice and that it goes, an alarm that rang too early, a flash that cannot be written.
- **Only the watch:** waking from light sleep for an alarm, and how exact a long sleep is.

### Declared memory of an app (`core/app/app_buffers.*`, `closing_reserve.*`, `open_app_memory.*`, `memory_declaration.*`, `services/memory/{esp,sim}/`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** on a heap that runs out where the test says so and never
  hands out zeroed memory (`core/app/tests/fake_heap.h`; it fails a test that gives a block back twice or never): all buffers or none, both
  kinds, zeroed again at every opening, the need just met and just missed, room for the page just enough and one byte
  short, the words of every refusal, and the order of opening and closing with an app that throws or asks to close at
  every step (`shell/tests/app_host_memory_test.cpp`, `app_host_reserve_test.cpp`). The reserve for closing is freed
  once and before anything else, whichever way the app closes. `shell/tests/app_table_test.cpp` finds a mistake in
  what a listed app declares, for every board.
- **With LVGL's own events (`tools/run_lvgl_host_test.sh`):** a canvas that draws from a buffer, closed with its page.
  Every test of closing runs with LVGL's memory used up: it gets none until the reserve is freed, then as much as the
  reserve holds (`ui_kit/tests/lvgl/lvgl_memory.h`), and closing holds less than a quarter of that, also while a list
  of 200 rows scrolls (`shell/tests/lvgl/closing_without_memory_test.cpp`). An app refused for its memory asks LVGL
  for nothing.
- **Simulator (`web_api_test_app_memory.mjs`, part of `web_api_test.mjs`):** the sample app with two internal buffers and
  a large one. It opens with just enough memory, and is refused in every way with the right words, in the log, the ledger
  and the list of failed allocations. `POST /api/_dev/memory` sets what fits, and the trace of the sample app says when a
  block is freed too early or too late. Without memory for the message either, only the log says why.
- **Only the watch:** that the two kinds come from internal RAM fit for DMA and from PSRAM, and a refusal and a closing
  with memory really used up.

### Time, tasks and closing in time (`core/time/`, `services/background_task/`, `shell/closing_time.h`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** a timed wait with a time of day that jumps back and forward, woken
  without cause, ended at the last moment; a clock that starts again at zero. A `BackgroundTask` stopped before its start, twice,
  from its own work, by two threads, just as it ends, while it needs the board lock of the thread that stops it, and one that
  does not hear the stop sign: it is left behind, its result is dropped, and it touches nothing of the app. All of it runs under
  the thread sanitizer too. A closing of exactly 0.5 s is not logged, one of 501 ms is, with the app's name.
- **Simulator (`web_api_test.mjs`):** the sample app is closed while its task works, also 20 times in a row.
- **Only the watch:** that a task gets the stack size it asked for and its stack is free again after the closing; which apps
  need longer than 0.5 s to close: `slow closing:` in `GET /api/logs`.

### The simulator's PSRAM and LVGL's memory in it (`services/memory/sim_psram*`, `sim_lvgl_memory.cpp`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** the large piece and the small ones to the byte, blocks that are refused,
  grow in place, move or shrink, no bytes, no block, and everything free again after it is given back; tasks that take at
  once, also under the thread sanitizer.
- **Simulator:** `tools/lvgl_memory_test.mjs <simulator binary> <port>`: an app without memory for its page while a finger is on
  the watch face, Music Eyes after the app list was scrolled, and the end of the simulator when a check of LVGL fails. Whether
  the UI thread hangs shows in `GET /api/_dev/sample`, not in `/api/_dev/resources`, which answers without it.
- **Only the watch:** how PSRAM really breaks into pieces, and what else takes it there: `malloc()` of more than 4 KB, the
  picture buffers of the display, statics. Widgets are larger in the simulator, because its pointers are. A block that LVGL
  does not get is in the list of failed allocations on the watch, not in the simulator. And with `{psram: 0}` set while an app
  is open, the freed reserve for closing comes back as small pieces there: LVGL gets blocks of up to 4 KB of it, none larger.

### What a closed app leaves behind in LVGL (`lvgl_blocks` of `GET /api/_dev/resources`)
- **Host (seconds, `node --test`, in `run_checks.sh`):** `tools/left_behind_test.mjs`: which apps are found, on a
  made-up watch.
- **Simulator:** `tools/app_leaks_test.mjs <simulator binary> <port>` opens every app three times like a tap and goes
  back; what it keeps from the first time it may keep. It finds a widget, a style with a property, a timer, a group and
  an event callback, one of each per opening. About three minutes; it starts the simulator itself. `Mic` is left out by
  name, with the reason; any other app that does not open or close fails it. `web_api_test.mjs` does the same with the
  sample app, over 20 openings.
- **Not found:** what is not LVGL's memory (`new`, `malloc()`; a style without a property), what an app makes only later
  than about a second after it was opened, as it is closed again by then, what stays behind after a button or a sub-page
  of the app was used, and the screens of other boards (QR Code has another one there). On the watch,
  `tools/soak_test.mjs`.

### The log (`core/log/`, `GET /api/logs`)
- **Host (seconds, `tools/run_lifecycle_host_test.sh`):** the ring of the last lines: full by lines and by bytes, long and
  cut lines, numbers across 2^32, no memory; tasks that add while others read, also under the thread sanitizer.
- **Only the watch:** that its block is in PSRAM, and the internal RAM an open and closed app no longer takes.

### Press-and-hold rows (`ui_require_hold()`, `ui_kit/hold_to_confirm.*`, `hold_press.*`, `press_end.*`) and push-to-talk
- **Host (seconds):** `tools/run_ui_kit_host_test.sh` builds every `ui_kit/tests/*_test.cpp` with its block: a
  full hold, every way a press can end, overlapping presses, the overflow of the clock, slow frames and a standstill of the UI.
- **With LVGL's own events (seconds, after a first run in each worktree that builds LVGL):** `tools/run_lvgl_host_test.sh` builds
  `ui_kit/tests/lvgl/` with LVGL alone. The test moves the finger, the button of an encoder, a key and the clock, which
  also goes on while LVGL stands still (`hold_standstill_test.cpp`, with what the fill of a held control shows then).
  `run_checks.sh` does not run it, as LVGL is not in this repository. Run it after a change in `ui_kit/` and with a
  new LVGL, on the version of the watch and that of the simulator, with `LIBS=<LilyGoLib-PlatformIO>/.pio/libdeps`:
  `tools/run_lvgl_host_test.sh $LIBS/twatch_ultra/lvgl $LIBS/emulator_watch_ultra/lvgl`.
- **Cards and their rows** (`ui_kit/card*.cpp`, `control_rows.cpp`, `info_row.cpp`, `value_row.*`, `picker_page.*`, `slider_row.*`,
  `signal_row.cpp`, `menu_row.cpp`): `card_row_test.cpp`, `control_rows_test.cpp`, `value_row_test.cpp`, `slider_row_test.cpp`,
  `found_rows_test.cpp`, `card_layout_test.cpp` and `theme_test.cpp` in the same folder, each on the size of the watch and of the small
  boards. The tests of `shell/` and of the apps run with them as well. **Not tested:** the fonts of the watch, in whose place are LVGL's
  own, so where a text ends in dots may differ by a few letters; the page for typing (`ui_open_text_page()`), and a card as a picture.
  `wiring/ui_kit_wiring.cpp`, which gives `ui_kit/` the fonts, the keys, the back key and the pages of the board, is **in no test**: `board_of_test.cpp`
  gives its own. A wrong font or a missing page shows in the pictures of the simulators (`tools/app_screenshots.mjs`; run the S3 and
  the pager too, as each board has fonts of its own). That the keys go on and off with a field shows only on the pager itself.
- **Going back with a finger or a key** (`ui_kit/back_swipe.*`, `follow_finger.*`, `swipe_bubble.*`, `back_key.*`, `way_back.cpp`):
  `back_swipe_test.cpp`, `swipe_interrupted_test.cpp`, `back_swipe_controls_test.cpp`, `follow_finger_test.cpp`, `swipe_bubble_test.cpp`
  and `back_key_test.cpp` in the same folder, with a finger on the watch and the S3 and a key on the pager. That a page over everything
  keeps the swipe to itself is in the tests of the ring page and the low battery page (`shell/tests/lvgl/`). What shows under a page
  that moves (`ui_kit/page_move.*`): `page_move_test.cpp`, `shell/tests/lvgl/launcher_under_app_test.cpp`, and with the real app list
  in the simulator `tools/back_swipe_view_test.mjs`. **Not tested:** the last screen; how fast the watch itself draws the slide.
- **The page with its title bar** (`ui_kit/app_page.cpp`, `title_bar.*`, `title_bar_hiding.*`): `app_page_test.cpp`, `title_bar_test.cpp`
  and `title_bar_hiding_test.cpp` in the same folder, on the size of every board, also with a page that is deleted, hidden or covered while
  its bar goes or comes. All tests of `ui_kit/`, `shell/` and the apps that open a page are on the real one. **Not tested:** the title in the
  font of the board, and that the round corners of the Ultra leave it whole; the pictures of the simulators show the first.
- **Simulator:** `tools/hold_rows_test.mjs <simulator binary> <port>` swipes over "Power off" and "Restart" at
  several lengths, also slowly and while the simulator stands still for 1.2 s, and holds them, also with the long press of the
  desktop. It starts the simulator itself, on a fresh card.
  `tools/app_list_drag_test.mjs`, started the same way, drags the handles of "Arrange apps".
  `tools/app_order_restart_test.mjs` arranges the categories too, and `tools/button_sleep_test.mjs` presses a button of the
  board on the face, the list and an app. **Not tested:** that a button wakes the real watch from light sleep. All refuse a port that
  is taken, and stop when their simulator ends (`tools/fresh_watch_test.mjs` checks that, in `run_checks.sh`).
  `tools/last_screen_test.mjs <simulator binary> <port>` (macOS only, about 80 s): Power off and Restart from Power and from the
  power menu on the face, while the timers of the shell go on behind the last screen; one look at a deleted object ends the
  simulator (libgmalloc). It lies over an open message. A power-off that is refused and a deep sleep that fails lead back to Power.
- **Leaving the watch** (Power, the power menu and the low battery): `shell/leaving_watch.*` and `last_screen.*` in
  `shell/tests/lvgl/leaving_watch_test.cpp` and `leaving_question_test.cpp`, with LVGL's own events over a power chip that the test scripts:
  the question when something runs, work that starts or ends while it is open or under the last screen, a chip that refuses, ship mode with
  USB in; `leaving_question_covered_test.cpp`: something over the question or a dark display, and a second tap on that; `leaving_question_left_alone_test.cpp`: nobody there; `leaving_without_memory_test.cpp`;
  `last_screen_test.cpp`: how it looks. That "Cancel" is the large button and that a hasty press counts for nothing: `ui_kit/tests/lvgl/message_advises_against_test.cpp`. The words are in `shell/tests/leaving_texts_test.cpp`, what counts as running in `services/power/tests/running_work_test.cpp`, the pages of
  the app for each kind of board in `apps/power/tests/lvgl/`. That a hold ends when its control is hidden or covered: `ui_kit/tests/lvgl/hold_out_of_sight_test.cpp`.
  **Simulator:** `apps/power/tests/power_screen_test.mjs <simulator binary> <port>` with a real upload and a recording of the desktop, from Power and from the menu;
  `apps/power/tests/question_covered_test.mjs` with an alarm, the low battery, the power menu and a dark display over the question, and two taps 100 to 1000 ms apart on "Stop", "Snooze" and "Not now";
  `apps/power/tests/question_left_alone_test.mjs` with nobody there and no memory to ask;
  `tools/running_work_test.mjs` starts each writer that runs there and looks what it says that it is. `tools/running_work_kinds_test.py` (in `run_checks.sh`) reads the same for all in the source.
  **Not tested:** Track Log while it records (the simulator has no fix, so only its text is read), sending to a real second watch, and every end of a real watch.
- **An almost empty battery:** when it warns and when it switches off is `services/power/low_battery.*`, with host tests of every edge
  (`run_checks.sh`); what is believed of the power chip is `battery_reading.*` and how long a file from another watch keeps the power on
  is `power_while_growing.*`, both there too; the page is `shell/low_battery_page.*`, with LVGL's own events. `tools/low_battery_test.mjs <simulator binary>
  <port>` (about eight minutes, as it waits for alarms; names of scenes after the folder for the pictures run only those) sets the battery with `POST /api/_dev/battery`, with short times, on the
  simulator of the watch. **Only the watch:** what the power chip really reads and that it goes off, a file that really comes from another
  watch, and the pager that ends giving power out. **Not tested:** the page on the other boards beyond its size, and the firmware upload and
  the desktop's own update as reasons to wait (an upload, a copy, a received file and a recording are), and that a recording keeps the power on
  until its file has its name: no test sees the moment between.
- **Only the watch:** how long its slowest frames are during a hold: beyond 200 ms the hold takes longer.
- **Only the watch:** the sound of the Walkie. Its talk button is `ui_kit/while_held.*`, which the test with LVGL's
  own events covers. What the Walkie itself does at the start and the end of the press is not tested: the simulator
  has no Walkie. While the page scrolls under the finger, talking goes on until the finger is lifted.
- **A message over a control that is held** (`ui_kit/key_holder.*`): `key_held_under_message_test.cpp`,
  `held_press_ends_once_test.cpp` and `message_in_key_event_test.cpp` in the same folder. **Not tested:** `create_msgbox()` of
  the old apps (`ui_tools.cpp`), and LVGL refusing memory once the message has the keys: LVGL ends the program then.

### The order of the app list (`core/app/app_order*`, `app_arranging.*`, `ui_app_list.cpp`)
- **Host (seconds):** `core/app/tests/`, in `run_checks.sh`: reading and writing the file, files of older firmware,
  damaged ones, apps that are not there, and saving without memory.
- **Simulator:** `tools/app_order_restart_test.mjs <simulator binary> <port>` starts the simulator again and again on
  one card: the order stays, also from a file of older firmware, and arranging the apps of a category by finger saves
  it. Run it after a change in these files. About a minute; it starts the simulator itself.

### Display speed setting (`display_speed.cpp`)
- **Host (seconds):** `tools/run_display_speed_host_test.sh` builds the setting with a faked config
  file and log under ASan/UBSan: a saved value keeps its meaning across firmware updates (0 Fast,
  1 Balanced, 2 Save memory; 3 was the withdrawn Extra fast and runs Fast), each speed asks for its draw-buffer rows, and the
  picker's order (fastest first) converts to and from the saved values.
- **Only the watch:** what each speed costs in internal RAM and gives in frame time (the table in
  `src/display/LV_Helper_v9.cpp`; measure with a `-D LILYGO_DISP_PERF` build).

### QR Code (`apps/qr-code/`)
- **Host (seconds):** `run_checks.sh` tests the texts and templates (`tests/`). `run_lvgl_host_test.sh` tests both
  screens (`tests/lvgl/`): the one of the watch and the one with the text field, and closing them.
- **Simulator:** `node apps/qr-code/tests/qr_code_screen_test.mjs <simulator binary> <port>` picks every template on
  the screen of the watch and opens and closes the app 20 times. It has no GNSS, so no "Location".
- **Only the watch:** "Location", and the codes of a connected Wi-Fi network.

### Mesh (`apps/mesh/`, `services/lora_radio/`)

- **Computer:** `tools/run_app_tests.sh mesh` checks the protocol against published examples (FIPS 197, packets of the
  Meshtastic test programs) and against openssl, damaged and cut-off packets, when it sends and holds back, both files,
  who keeps the node open and whom it gives way to, and with an LVGL folder the screens. `services/lora_radio/tests/` has a radio chip that refuses or never answers.
  `tools/run_library_host_test.sh` checks when the sleeping watch wakes for its radio (`src/radio/RadioSleep.h`).
- **Simulator:** `node apps/mesh/tests/mesh_screen_test.mjs <simulator binary> <port>` lets another node, written in
  JavaScript with its own AES, talk to the app; `mesh_background_test.mjs` beside it to the watch without the app.
- **Watch, open:** everything on the air, see "To check on the watch" in `docs/mesh-roadmap.md`.

### BLE Scanner (`apps/ble-scan/`)
- **Host (seconds):** `run_checks.sh` tests the device list, the texts, the options, when the next scan comes, closing
  from every state, and the desktop's report (`tests/`), against a Bluetooth scanner that hears what the test says.
  `run_lvgl_host_test.sh` tests both screens (`tests/lvgl/`): the one of the watch and the one of other boards.
- **Simulator:** `node apps/ble-scan/tests/ble_scanner_screen_test.mjs <simulator binary> <port>` presses the
  buttons and opens and closes the app until 20 rounds leave no timer, memory or task behind. macOS only. The simulator
  has no Bluetooth, so the list of devices is only in the LVGL tests. `web_api_test.mjs` tests the desktop's scan.
- **Only the watch:** real devices, how long closing takes while a scan runs, and what Bluetooth takes of internal RAM.

---

## Tier B — Screen-only apps (no web API)

LVGL apps with a `ui_*.cpp` but no `web_tool_*.cpp`. No contract to assert over HTTP. Options:

1. **Compile + register check** — the cheapest guard: does it build and appear in the launcher?
   (cf. [eval-loadable-native-apps.md](eval-loadable-native-apps.md)).
2. **Drive the native screen** via `/api/screen` + `/api/input` on the sim — possible but **flaky**
   (gesture over-travel, tab taps miss); see the `drive-native-sim-screen` memory. Use for a smoke
   click-through, not precise assertions.
3. **Factor the logic out** of the LVGL callback so it's unit-testable (what the web tools already do).

Screen-only today: `compass`, `i2c_scanner`, `i2s_test`, `keyboard`,
`music_eyes`, `music_player`, `nes`, `paw_mouse`, `trackball`, `trackball_tdeck`, `ws2812`,
`usb_disk`, `theme`, `watch_face` / `watch_face_edit` / `watch_pages`,
`quick_settings`, `clock_tools`, `ir_remote` / `ir_universal` (UI side).

---

## Tier C — Needs physical hardware (real RF / sensors / peripherals)

The sim stubs the driver, so the **contract** layer is Tier-A testable, but "does it actually
transmit / receive / read a real value" is **only** confirmable on the watch. For these, the mock/sim
proves your code is correct; a short hardware pass proves the radio/sensor is wired right.

| Hardware | Driver | Modules | What only the watch confirms |
|---|---|---|---|
| ESP32 Wi-Fi | (SoC) | scan, analyzer, sniffer, deauth, beacon, evilportal, wardrive, airspace, sentinel, presence | sees/affects real APs; RSSI; packet injection |
| BLE | (SoC) | ble_scanner, ble_hid | sees real devices; HID pairing |
| LoRa | `hw_sx1262/sx1280/lr1121` | lora, lorawan, lora_hub, walkie | real RF link, range, join |
| Sub-GHz | `hw_cc1101` | cc1101_tool | 433/868 capture + replay |
| 2.4 GHz | `hw_nrf2401` | nrf24 | nRF24 channels/packets |
| FM/AM | `hw_si4735` | radio, si4735_radio_wf, net_radio | real tuning / audio |
| NFC | PN532 | nfc, nfc_emulation, pn532 | reads/emulates a real card |
| IR | IR LED/RX | ir_player, ir_recorder | captures/replays a real remote |
| GPS | GNSS | gnss, navigation, track_logger, sensor_logger | real fix |
| Sensors | IMU, MAX30102, INA219, thermal, mic | sensor, max30102, ina219, thermal, microphone, recorder | real readings |
| Peripherals | USB, vibration motor, WS2812 | bad_usb, usb_disk, vibration, ws2812 | host enumeration; physical output |

---

## Recipe for any module you don't understand

1. Read its `web_tool_*.cpp` (not the 1000-line `ui_*.cpp`) — the handler is the spec.
2. Write the contract as 3–5 plain assertions (start→running, stop→idle, double-start→joins, finish→event).
3. Run on the **mock** (seconds).
4. Run the same on the **sim** (real UI/task code).
5. Flag what only hardware can confirm and leave that for the physical watch.

If a module is Tier B (no `web_tool_`), the fastest honest coverage is compile+register, then unit the logic.
