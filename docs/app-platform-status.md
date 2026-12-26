# App platform: status

The plan is [`next-step-sd-apps-and-memory.md`](next-step-sd-apps-and-memory.md). This file says where the work is,
so another session can take over. Scope of the current work: steps 1 to 3.

Branches: `feat/app-platform` in LilyGoLib and in LilyGoLib-PlatformIO. Both are needed: the second one sets C++17.
Neither is pushed.

## Milestones

A fresh session starts after each milestone and takes over from this file. A milestone is finished when its units are
reviewed, merged and checked, no agent is running, and this file is up to date and committed. Only one session
coordinates and merges at a time: the old one stops when the new one starts. Milestones may overlap: another session may
write one unit that depends only on settled parts, and hands it to the coordinator to merge. The coordinator does this without asking again: once
everything is clean it commits on `feat/app-platform` and starts the new session for the next milestone (the user,
2026-12-25). Pushing still needs a question.

| Milestone | Contents | State |
|---|---|---|
| M1 | Step 1: preparation, memory tracking, Monitor screens | In progress |
| M2 | Step 2: contract, registry, `lifecycle/` moved below `core/`, declared resources | In progress |
| M3 | Step 3, pilots: QRCode, then BLE Scan, then the contract review | QRCode started early, in a session of its own |
| M4 and on | Step 3: one milestone per app group of the plan. Then stop and report | Open |

## Now

- `unit/hold`: merged (41cc272), all checks after the merge passed: host tests, API and UI tests on the simulator and the
  mock, 92 of 92 screenshots equal, watch build. What only the watch can show is under "Open checks".
- `unit/memory`: merged (cb05865) after four reviews, all checks after the merge passed: host, API and UI tests, 92 of 92
  screenshots equal, watch build. The reviewers' tests are in `review-tests/memory/`.
- `unit/monitor`: the Monitor screens for it, watch and desktop. Written (6e412c9), read by the coordinator without a
  finding, in review. Its watch build comes after the review. When it and `unit/contract` are both in: `memory_page.cpp` listens for the deletion of its page, which
  the structure check forbids in `apps/`; give it a named exception until the Monitor is rewritten, and reduce its
  `shared_widgets.h` to what `ui_kit/` does not have.
- `unit/web-log`: merged (13ffdb4): the last 200 lines of the web log in one block of PSRAM, 17,600 bytes. Reviewed,
  its three minor findings fixed and checked by the coordinator. All checks after the merge passed: host,
  API and UI tests, 92 of 92 screenshots equal, watch build (4,456,005 bytes of flash, 114,592 of RAM). Only
  `hold_rows_test.mjs` failed one of its checks once ("Power off: ready for a hold after a swipe: the screen changed") and
  then passed three times, twice of them on an equally busy Mac: cause unknown, look into it if it happens again. The reviewer's probes are in `review-tests/web-log/`.
- `unit/contract`: the third review found one serious fault, brought in by a fix of the second: closing an app while memory
  is short lets LVGL ask for memory, and on the watch one refused request restarts it. A first fix (081d8f5) tried to
  avoid every request; its review found further ways in and new faults. **Decided instead:** `release_page.cpp` goes back
  to its behaviour of 5398a57, and the shell holds a block of PSRAM while an app is open and frees it as the first step of
  closing, so LVGL's requests are served (it allocates with `ps_malloc` on the watch).
  Its size is 64 KB: with the watch's sizes the worst case the reviewer could build takes 15.8 KB, an ordinary page 1.3 KB. The block is built in
  `unit/app-memory`, which has the heap interface for it. So this unit is merged with that gap named, and the gap closes
  with the next merge. The way back is committed (75b98e0). Left here: the keyboard's promise, two minor points, then all checks and the merge.
  Tests of the reviewers are in `review-tests/contract/`.
- `unit/app-memory`: declared buffers and declared need. From `unit/contract` with `feat/app-platform` merged in, so it
  already holds that merge and its conflicts, solved. Allocated after the resources are taken, freed after the page is
  deleted. **Written** (4075317), tests pass on the Mac and the simulator; read by the coordinator without a finding.
  Review of 426c89d finished: one serious finding (nothing checks that PSRAM still has room for the page after the
  buffers were taken) and six minor ones, all being fixed; tests in `review-tests/app-memory/`. Now it gets the reserve for closing, see above, and merges `unit/contract`;
  the same reviewer then checks what is new since 426c89d. Watch and pager are built once after that.
- `unit/owners`: one owner at a time for microphone, speaker and LoRa radio; Recorder, Mic, LoRaWAN and LoRa Hub first.
  Started from 426c89d of `unit/app-memory`. The users are listed and the
  design is approved: the watch app wins, the desktop is asked to let go first (a recording is saved, music stops, LoRa
  goes to standby). **Decided by the user on 2026-12-25:** a desktop recording wins over opening Mic, which is then
  refused; the same for Music Eyes. Recorder and Walkie end the recording, as today. If the part is not free, the app is refused with the usual notice. Alarms and other short sounds claim nothing.
- `unit/qr-code`: **ready to merge** after `unit/contract` (217fef2, two reviews, read by the coordinator; its session has
  ended its work). At the merge: `qr-code` in `shell/tests/app_table.h` gets `nullptr` in place of its `app_t`, the list of
  host tests is solved with `unit/test-tools`, and the plan's "QRCode is `domain/` and `ui/`" gets `infrastructure/`.
  Not run yet: mock tests, pager build, screenshots of the other apps. BLE Scan waits for declared resources.
- `unit/test-tools`: host tests that compile only what changed, on several cores, and find new tests by themselves; a check
  for test helpers with the same name; `run_app_tests.sh <id>`. Being written, from 5c3af93.
- `unit/wifi`: Wi-Fi that does not get back on the network. **Paused** at 030f982 to leave the Mac to the milestones; the
  worktree is clean. All six findings of its review are fixed, `run_checks.sh` passed (337 lifecycle and 14 station
  tests). Left: simulator build, API test and watch build of 030f982; two deliberate faults that did not compile, and some
  for the changed access point rule; then a second review, because one finding was serious. For that reviewer: a running
  join gets up to 30 s before the access point opens, so it can take about 50 s; the same network chosen again during its
  own join can still be cut off by a late event; each reason is logged once per outage.
- Merging `unit/contract`: the conflicts with the memory tracking are solved in the merge commit of `unit/app-memory`.
  Files of `services/` that need the watch or the simulator go one folder deeper (`esp/`, `sim/`, `hal/`).
- Decided for `unit/contract`: `app_list.cpp` has one line per app and no `#if`; the structure rules are not loosened.
- `~/Development/app-platform-build/merge_checks.sh <name> [env...]` runs all checks of the merged branch, results in
  `main/checks/<name>/`. The screenshot run ends with "STUCK Mic": the known fault of Mic, which is last on purpose.

Next, in this order:

1. Finish, review and merge `unit/contract`, then `unit/qr-code`, with all checks after each.
2. Finish, review and merge `unit/monitor`.
3. Move `lifecycle/` below `core/` in a commit of its own; its `platform/` and `resources/` belong in `services/`.
4. Test tooling, right after `unit/contract` is merged: the host tests compile only what changed and on all cores (now
   over 100 files one after another, each time); `run_checks.sh` finds new test files by itself, the structure check refuses untested logic, and
   `run_app_tests.sh <id>` builds one app alone. Before the pilots.
5. `unit/app-memory`, then `unit/owners`, then exclusive mode.
6. A reserve for exceptions, 1 KB of internal RAM: `-Wl,--defsym=__cxx_eh_arena_size_get=exception_pool_size` in the
   build settings with a function that returns 1024 (`--wrap` links but does nothing), and `abi::__cxa_get_globals()`
   once at the start of the UI task and the web server tasks. Only linked so far; try it on the watch with memory used up.
7. Small unit, right after `unit/contract` is merged: a check in `ui_kit/` that only compares pointers takes the place of
   every `lv_obj_is_valid()`, and the structure check refuses that name.
8. Merge `unit/wifi`, then try it on the watch, see "Open checks".

## Rules for the work

- Read the plan first: "Must-have: structure and code rules" and "The app contract" are requirements.
- Nothing is committed to `dev`. Merge `dev` into `feat/app-platform` between groups, when both are green. Leave the
  main checkouts and the worktrees and branches of other sessions alone.
- Ask the user before pushing, resetting or flashing the watch. No pull request.
- Commit messages are one line, without a trailer.
- The look of the watch and the desktop stays the same, apart from the additions in the plan.
- One agent writes one unit in its own worktree and does not change the contract, services or `ui_kit`. Another agent,
  which gets only the diff and the must-have section, reviews it. The coordinator reads the diff too.
- **Review, fix, merge.** This holds for every unit, and for every session (made faster by the user on 2026-12-25):
  1. A reviewer that did not write the unit reports its findings, each as serious, minor, or older than the unit.
     Serious: a crash, lost data, wrong behaviour a person can notice, or a break of the contract or the structure rules.
  2. An agent fixes all serious and minor ones, each bug with a test that fails without the fix.
  3. After serious findings a new reviewer checks the fixes and the whole unit again. After minor ones only, the
     coordinator checks the fixes against the list, runs all checks and merges, without another review.
  4. A fault that is older than the unit goes to "Known problems" and gets a small unit of its own later. It does not
     hold up the merge, unless the unit makes it worse.
  A finding is never dropped silently. If it is wrong or cannot be fixed in the unit, the reason is written below under
  "Review findings not fixed" and the user is told; the next reviewer gets that list.
- Depth of a review: deliberate faults and tests on several boards for the contract, memory, closing and shared services.
  For an ordinary app: read the diff, run its tests, a handful of faults in its own logic.
- One firmware build at a time on this machine. Watch and pager are built at the end of a unit, not after each commit.
- Work that does not depend on a unit still in review starts right away.
- Every unit has automated unit tests for its corner cases, by "Automated unit tests" in the plan. The brief lists the
  cases, the reviewer looks for missing ones, and a unit without them is not merged.
- New agents run with raised thinking effort, set explicitly when they are started: high for implementers, extra high
  for reviewers and for work on the contract, memory or threads.
- Every agent reports to the coordinator about every 5 minutes, in at most 5 lines: done, doing now, test and build
  results actually seen, problems, what is left. Put this in every brief. The coordinator passes a short summary to
  the user every 5 minutes while agents run. Each new session sets this up again when it starts, with a repeating
  5-minute check, and removes the check when no agent is running.
- After each merge: structure check, host tests, watch and simulator builds, API and UI tests, screenshot comparison.
  The pager is built after each group. At most three app agents at a time, and none in parallel for the pilots.
- No SD card is available: use a fresh test card folder in the simulator. Anything that needs the watch or a real card
  goes to "Open checks", not to "Done".
- Stop and report after step 3. Steps 4 to 8 are not part of this work.

## Progress

| Step | Unit | State |
|---|---|---|
| 1 | C++17 on the watch and in the simulator | Done. Starts on the watch and opens apps, 2026-12-25 |
| 1 | Structure check, `tools/check_architecture.py` | Done, 337 exceptions |
| 1 | "Before" screenshots | Done, see below |
| 1 | Memory tracking | Done, 2026-12-25. Real shortage, FAT and light sleep are only testable on the watch |
| 1 | Web log out of internal RAM | Done, 2026-12-25. The saving in internal RAM is only measurable on the watch |
| 1 | Monitor screens for memory | In review, `unit/monitor` |
| 2 | App contract: interfaces in `core/app/` | Done |
| 2 | Registry, shell, adapter, ids | In progress, `unit/contract` |
| 2 | Declared buffers and need | In review, `unit/app-memory` |
| 2 | One owner per shared part | In progress, `unit/owners` |
| 2 | Exclusive mode | Open |
| 3 | QR Code | In progress, `unit/qr-code` |
| 3 | The other apps | Open |

## Sizes

Bytes, as PlatformIO reports them at the end of a build.

| After | Watch flash | Watch static RAM | Pager flash | Pager static RAM |
|---|---:|---:|---:|---:|
| Start, e352bcd | 4,442,193 | 113,808 | 3,072,193 | 95,356 |
| C++17 | 4,439,037 | 113,808 | 3,071,481 | 95,356 |
| Press-and-hold fix, 41cc272 | 4,439,881 | 113,808 | not built | not built |
| Memory tracking, cb05865 | 4,455,525 | 114,600 | not built | not built |

## Contract changes

- `create()` takes an `AppContext`, so declared buffers reach the app without static variables.
- `AppContext` also has an `AppCloser`, the only way for an app to ask to be closed, for example from its own button.
- `AppFrame` says whether the shell draws the title bar and page, or the app fills the screen.
- `icon` is an untyped LVGL image source, because `core/` does not know LVGL.
- The registry asks `is_available()` before it checks that a description is complete, so an app left out of the build keeps its line in `app_list.cpp` and needs no `create()`.
- Closing is specified as idempotent ("Closing an app: specification" in the plan): after a successful close, closing again does nothing.
- Closing properly is a duty of every app (rule 5 there), with tests. No Future and no function that waits for a close: decided by the user.

## Accepted changes to the look

- Apps take their colour from the category in their description. Renamed apps fell back to the grey of "Tools", because
  the colour table used their old names. BLE Scanner is now blue and Sensor green in the coloured style; LoRa Hub, Walkie
  Talkie, IR Recorder and IR Player should change in the same way, not seen yet. Decided by the user on 2026-12-25. The "before"
  screenshots of BLE Scanner and Sensor are replaced when `unit/contract` is merged.
- Every board shows the same app names, the ones the watch has. On boards without the watch UI 12 names change, for
  example BLE Scan to BLE Scanner, LoRa to LoRa Hub and IMU to Sensor. Old names must still lead to the app. Decided by
  the user on 2026-12-25.
- Short names under the icons of boards without the watch UI stand only where the full name does not fit, and are
  recognisable from it (list in `shell/app_grid_label.cpp` of `unit/contract`). Shown to the user on 2026-12-25, no objection.
- The title of an app's main page is its name in the app list, without exceptions, on the watch too: Microphone becomes
  Mic, NFC Reader becomes NFC, Wi-Fi Sniffer becomes WiFi Sniffer. Other boards: QRCode, SD Manager, IR Remote and
  Radio+WF become QR Code, Files, IR Send and Radio. Decided by the user on 2026-12-25. Replace the "before" screenshots
  of the changed pages when `unit/contract` is merged.

## Open checks

On the watch:

- Colours of LoRa Hub and, where a board has them, Walkie Talkie, IR Recorder and IR Player.
- Real memory numbers and the first soak run: going on, with a measuring build of `unit/memory` (f7c973f not included).
  `~/Development/app-platform-build/device/` has that build and the results in `run/`; `watch-backup/` has a full copy of
  the watch from before, which contains passwords and must not be shared or committed.
- Wi-Fi was also lost without Bluetooth: 18:52 to about 19:01, and again from about 19:04.
- Wi-Fi of the watch, code from before this work and not changed by it. On 2026-12-25 it was lost four times between
  18:04 and 18:22, cause unknown. After a restart (18:24) and after the last Bluetooth app (18:46) it did not get back on
  the network for minutes, with a try every 15 s. Seen in the log: after a Bluetooth pause the watch opens its own access
  point after 1 to 3 s instead of 20 s. From the code: `web_plat_net_tick()` keeps `s_sta_lost_since` over the pause.
  Found in the sources by `unit/wifi`: every `WiFi.begin()` disconnects first, so our own retry (after 5 s, then every
  15 s) cut off any slower join; after disconnect reason 2 the core still says "connected", so nothing joined again.
  Not proven on the watch, and why Wi-Fi is lost in the first place is unknown.
- `unit/wifi` on the watch, with `/api/logs` saved after each step: time from "joining" to "on the network" after a
  restart; BLE Scanner opened and closed once and five times quickly (no second "joining", no access point within 20 s);
  router off for 2 minutes and on again, once with a phone on the access point; a wrong password; Wi-Fi off during a
  join; no saved network and phone setup; 10 minutes of sleep, then a touch; an hour with the screen on, noting reasons.
- Decided by the user on 2026-12-25: in light sleep, with no browser connected, the watch joins Wi-Fi again only after a
  touch or an alarm, as before. Rejoining by itself would cost battery. This is no fault to fix.
- That Power no longer restarts the watch by itself, now that `unit/hold` is merged. It happened once, at 18:24. With it:
  "Arrange apps" and the talk button of Walkie after a short back swipe; Walkie is not in the simulator.
- `unit/web-log`: the block is really in PSRAM, opening and closing an app no longer keeps 76 to 80 bytes of internal RAM
  per log line, and a "no PSRAM" message right after `Serial.begin()` reaches a connected computer.
- The low-memory notice (largest block under 20 KB) does not appear in normal use, also with Bluetooth and the web
  desktop on.

- Memory tracking: memory really used up; a burst of failures and the change of files on the FAT flash (the old file is
  deleted before the rename; the Mac cannot show a fault there); the 12 KB of room it asks for (calculated, not
  measured); the history after light sleep; a soak run while Wi-Fi is down.

- `unit/owners`: how long Recorder waits for the microphone of a desktop recording, in `/api/logs`: "recording ended, the
  microphone is free after … ms" (12 ms in the simulator; a read of the watch's driver may take 100 ms). The recording is
  whole, and Recorder records at once. Desktop music stops for Player and Recorder without a click or a rest of the
  file. LoRa Hub and LoRaWAN keep the frequency they set for longer than 2 s after the desktop listened, and the
  desktop receives again afterwards. LoRaWAN, Recorder, Player and Net Radio are not in the simulator.

- `unit/exclusive-mode`: a download of 20 MB from the desktop while BLE Scanner opens. Before, the watch could stand
  still there and restart after 20 s: read in the code and shown in the simulator, never seen on a watch. Now the app
  opens within about 1 s and the download breaks off. `/api/logs` says "[web] the server took … ms to stop" when the
  stop takes over 0.5 s. The same with a page that is open and idle, with the screen mirrored, and with a firmware
  upload (BLE Scanner is refused).

- `unit/exclusive-mode`: a Wi-Fi scan of the desktop ends when an app pauses the background scans, and the next scan works
  again. How long `esp_wifi_scan_stop()` takes is only known from the documentation.
- `unit/exclusive-mode`: audio paused while the desktop plays music and while a beep sounds. `/api/logs` has "audio worker
  exits for a pause" and its 16 KB are free before the app opens. The simulator has no player task.
- `unit/exclusive-mode`: the desktop is told before its connection goes: open BLE Scanner with the desktop open, its
  banner has to name the app at once. Whether the message leaves before the radio goes off is not known.
- `unit/exclusive-mode`: pausing the web desktop alone, once an app declares it. The simulator does it with a real
  server; on the watch the memory it gives back and the return with little memory are not measured.

With a real card: none yet.

## Review findings not fixed

- `unit/memory`: with no memory left at all, a `throw` anywhere in the firmware still restarts the watch, because the
  C++ runtime has no reserve for exceptions here. The unit avoids it by asking for room before its own work; the rest is
  a unit of its own (next list, 6). Another task can still take the memory between the question and the work.
- `unit/contract`: a bare widget whose style gives it a layer only once it is no longer pressed makes LVGL ask for memory
  once while the page lets go. Seen in a contrived test of the reviewer, the cause is read in LVGL's code and not
  traced; no app that does this is known. Left as it is, because it needs such a style on a pressed widget at that very moment.

## Known problems found on the way

- With no PSRAM left at all, a touch already restarts the watch: LVGL starts a timer for it (`ui_navigation.cpp`) and is
  refused. The reserve only helps once an app is closing, for whatever reason. Seen by the reviewer in a test. Older than
  this work, and it takes all of 8 MB being used up; the check before an app opens makes that less likely.
- **`lv_obj_is_valid()` is not safe on the watch.** In LVGL 9.6 it is another name for `lv_obj_is_in_widget_tree()`, which
  reads the widget it is asked about; 9.5, in the simulator, only compares pointers. Asked about a deleted widget it reads
  freed memory and can answer "valid", so the code goes on with a widget that is gone. Read in both sources, and seen by
  the address checker in a test of `unit/contract`. About 40 calls in `ui_tools.cpp`, `ui_navigation.cpp`,
  `ui_watch_pages.cpp`, `ui_gnss.cpp`, `ui_ws2812.cpp` and `ui_wireless.cpp`; not checked which of them can get a deleted
  widget. Older than this work.
- With an encoder: held down while an app closes, letting go afterwards clicks an icon of the launcher. Older than
  `unit/contract`, found by its reviewer. It needs an encoder, so the pager. For a small unit of its own.
- Mic: when the microphone does not start, its error screen has no way back. Always so in the simulator. To fix
  in the rewrite of Mic.
- Hold bug: a back swipe that is too short and starts on "Restart" in Power still fires the hold and restarts the watch.
  Seen in the simulator from before the work, so `dev` has it too. LVGL reports the cancelled touch
  (`LV_EVENT_INDEV_RESET`), but the hold code does not listen for it. Very likely the cause of the restart at 18:24.
- LoRa Hub: "Send" sends as soon as it is touched (`ui_lora_hub.cpp`, about line 2125), so a back swipe that starts on it
  should send the message too. Read in the code, not tried. To fix in the rewrite of LoRa Hub.
- Walkie keeps sending while the page scrolls under the finger, until it is lifted: LVGL reports no end of the press then.
  To fix in the rewrite of Walkie.
- Press-and-hold rows, older than `unit/hold`: without memory for its state the row loses its protection, so a plain tap
  acts (`ui_require_hold_hint()`); a row whose page is hidden while held still acts, no place that does this is known; with
  an encoder, in the simulator only, the fill stays when the focus moves away. For a small unit of its own.
- A notification from the web or a rule that arrives while a message is open is listed and answered with "ok", but never
  shown (`ui_msg.cpp`). Two message boxes on top of each other lose the keyboard focus (`ui_tools.cpp`), which matters on
  the pager; read in the code only. For small units of their own.
- The beep of Presence claims no speaker (decided). While Recorder plays or Walkie Talkie talks it disturbs the sound, and
  its end switches the amplifier off under them.
- Walkie Talkie is described as "over LoRa" but talks over ESP-NOW (`shell/old_apps/radio_apps.cpp`). `ui_radio.cpp` and
  `ui_audio.cpp` belong to no app in the list any more. To clean up in step 3.
- `POST /api/audio/stop` of the desktop also ends what the watch's own Player plays. So it was before; the new
  contract would allow to refuse it.
- The desktop test "Nearby peer appears in separate list" fails now and then.
- First run on the watch, 33 apps opened three times each without a crash: about 100 KB of internal RAM free at rest and
  no failed allocation. 76 to 80 bytes went at each opening until the web log had its 200 lines; its short lines lie in
  internal RAM, up to about 14 KB. The largest block fell by 4 KB after BLE Scanner and again after Sentinel. GNSS
  keeps about 16 KB for some seconds after it is closed.
- Second run on the watch: BLE Scanner and Sentinel 20 times each, no restart. Free internal RAM after closing went from
  100.7 to 94.8 KB with BLE Scanner and levelled off, then stayed at about 94.3 KB with Sentinel. Largest block 78 to 82 KB.
  Then Settings and WiFi 5 times, Sensor, Music Eyes, Terminal, Mic and Display Test 3 times: no restart, free 91 to 92 KB.
  Not finished: Power (open at the restart at 18:24, not tried again). Left out on purpose: the apps that attack networks
  (Deauth Flood, Beacon Spam, Evil Portal).
- QR Code, older than its rewrite: the WiFi code always says "no password", so a phone cannot join a protected network with
  it. Location can say "no fix" although there is one, when the web page asked for the position within the last second.
- Two file calls of the web server run without the board lock, older than `unit/exclusive-mode`: `handle_static()` in
  `web_core.cpp` closes its file without it, and the capture log of Evil Portal is written without it. They can meet the
  display or the radio on the shared bus. Read in the code only.
- Some answers of the web server say "ok" although nothing happened, older than `unit/exclusive-mode`: `web_ui_call()`
  gives up when the UI task is busy for 3 to 10 s, and its `false` is ignored. `handle_sd_mount()` in `web_core.cpp`
  then answers "ok" and publishes a card that was not mounted; 38 calls in the web files ignore
  it, not checked which of them give a wrong answer. Read in the code only. For a small unit of its own.
- `tools/web_api_test.mjs` does not say that its simulator needs a fresh card from `tools/make_test_card.sh`; started
  without one it fails in places that have nothing to do with the change under test.
- LVGL needs memory while it deletes a page (14 to 15 requests with 9.6). If there is still none then, the watch restarts.

- Wi-Fi, older than `unit/wifi`, read in the code: the watch's own access point also opens 20 s after a Wi-Fi tool took
  the station off, over the running tool (`web_core.cpp`, only phone setup is excepted; with Evil Portal it would replace
  the portal's). And if the first join since the start is cut off by "Forget network" or Wi-Fi off, the core may join
  again by itself. To fix with the Wi-Fi tools.

## How to build and check

- `~/Development/app-platform-build/` holds one folder per unit of work, each with a source worktree and its own
  copy of the build project. `new_unit.sh`, `build.sh` and `drop_unit.sh` there create, build and remove them.
  `main/` is the integration build of `feat/app-platform`. `baseline/` has the simulator program and screenshots from
  before the work.
- `tools/run_checks.sh` runs the structure check and the host tests.
- `tools/run_still_sim.sh <program> <port>` starts a simulator with a fixed clock and fixed sensor values;
  `tools/app_screenshots.mjs` takes and compares the screenshots.
- Simulator build does not have: Accel, BLE HID, Compass, GNSS, INA219, IR, Keyboard, LoRaWAN, NRF24, Net Radio,
  Player, Recorder, Sub-G, Thermal, Track Log. Their screens cannot be compared.
