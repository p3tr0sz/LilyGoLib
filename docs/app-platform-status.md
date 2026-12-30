# App platform: status

The plan is [`next-step-sd-apps-and-memory.md`](next-step-sd-apps-and-memory.md). This file says where the work is,
so another session can take over. Scope of the current work: steps 1 to 3.

Branches: `feat/app-platform` in LilyGoLib and in LilyGoLib-PlatformIO. Both are needed: the second one sets C++17.
`feat/app-platform` of LilyGoLib is pushed, last on 2026-12-27 in the evening at the user's word, without a pull request. `dev` is at b0db562: it does not have
the stricter structure check and the BLE Scanner correction yet. Every further push, and every merge into `dev`, needs a question.

## Milestones

A fresh session starts after each milestone and takes over from this file. A milestone is finished when its units are
reviewed, merged and checked, no agent is running, and this file is up to date and committed. Only one session
coordinates and merges at a time: the old one stops when the new one starts. Milestones may overlap: another session may
write one unit that depends only on settled parts, and hands it to the coordinator to merge. The coordinator does this without asking again: once
everything is clean it commits on `feat/app-platform` and starts the new session for the next milestone (the user,
2026-12-25). Pushing still needs a question.

| Milestone | Contents | State |
|---|---|---|
| M1 | Step 1: preparation, memory tracking, Monitor screens | Done: merged, soak run finished on 2026-12-26 |
| M2 | Step 2: contract, registry, `lifecycle/` moved below `core/`, declared resources | Done on 2026-12-26: all units reviewed and merged. Run on the watch; what needs hands, a card or another board is under "Open checks" |
| M3 | Step 3, pilots: QRCode, then BLE Scan, then the contract review | Done on 2026-12-26: both pilots, the contract text after them, BLE Scanner's old flaws and the lwIP timer are merged; tests on the watch below |
| M4 | Step 3: what the apps need (haptics, core parts, clock, `ui_kit`), then Vibration, Sensor and Stopwatch | Done on 2026-12-27: all units reviewed, merged and checked, run on the watch except for what needs hands. After it: dark apps, missed alarms and the last screens |
| M5 | Step 3: the rest of group 2, waves 2 and 3 of `contract-review.md`, section 7: Timer, Alarm, SD Card; then Display Test, Help, Power. Beside it a small Steps app | Started by the user on 2026-12-28. Briefs: `briefs/milestone-5/`. Steps, Timer, Alarm, Help and SD Card (`services/storage/` and `apps/sd-card/`) are merged. `unit/sensor-signal` is merged too (the watch counted no steps). Display Test with the buttons of change 9 is merged too. The full check of all of them passed on e95e29e7 (2026-12-30), which is in `dev`. `unit/card-lock` and `unit/web-card-lock` (nobody touches the card without a lock) are merged on top, then `unit/alarm-says-when` and Power, the last one (`unit/m5-power`). The full check of all of it passed on f4901cc8 (2026-12-30), which is in `dev`. **Finished on 2026-12-30** |
| M6 and on | Step 3: one milestone per app group of the plan. Then stop and report | Open. The inventories are written, see `app-platform/briefs/` |

## Next steps (written on 2026-12-28)

1. **`unit/low-battery` is merged** (897e0f5): the warning below 3.3 V, reviewed twice. Most of its 55 KB of flash is the picture of the battery.
   **`unit/step-counter` is merged** (6223612): "Count steps" in Settings > Steps, on by default, counts in the background, starts again at midnight. Two reviews without a serious
   fault. `step_counter().save_now()` is called before every end that a person chooses: power off, sleep, restart, the low battery, "reboot" and new firmware from the desktop; not in
   `hw_crash_restart()`. `tools/steps_saved_at_the_end_test.mjs` tries eight ways.
2. **All checks for both together passed** on 7725966 (`main/checks/low-battery+steps/`): LVGL 629 on both versions, API 746 on the simulator and 450 on the mock, UI 244 and 254, firmware
   for the three boards. Pictures: `monitor-3`, `sensor-0` and `settings-1` (the Steps row) differ, as expected. Firmware for the watch: `device/run/low-battery+steps-7725966.bin`.
3. **`unit/hold-standstill` is merged,** see 6. All checks after it passed on 9697584 (`main/checks/hold-standstill/`): LVGL 642 on both versions, the same three pictures differ, firmware for the three boards. For the watch:
   `device/run/hold-standstill-9697584.bin`, MD5 dc9496e3; it has all three units. **`unit/real-cards`** (correction 4), brief in `briefs/real-cards.md`: the first half is merged: fonts, colours, styles, cards, rows and the signal row are in
   `ui_kit/`, the root hands in what only the board knows (`wiring/ui_kit_wiring.cpp`). One review, nothing serious: old and new rows were compared on five boards. All checks after it passed on c422597 (`main/checks/real-cards-1/`): LVGL 698 on both versions, the same three pictures differ, firmware for the three boards.
   The second part is merged too: back swipe, its arrow and the pager's back key (b490929). Its review found nothing serious; old and new were compared with random fingers and keys on three boards, also with a second finger and with pages that come up in mid-swipe
   (`review-tests/back-swipe/`, the better player). LVGL 751 on both versions. All checks passed on eefa980, with `unit/wiring` (`main/checks/wiring+back-swipe/`): LVGL 771 on both versions, the same three pictures differ, firmware for the three boards.
   **The last part is merged:** page and title bar (ec0fb83), so `ui_kit/`, `shell/` and the new apps take no widget, colour, font or page from the root any more. The review found one use of freed memory, fixed with tests; LVGL 804 on both versions.
   All checks after it passed on c6ad750 (`main/checks/page/`): LVGL 804 on both versions, the same three pictures differ, firmware for the three boards; for the watch `device/run/page-c6ad750.bin`, MD5 bbc1b763.
   The last tests of the review are merged as well (d3a46b5, LVGL 807). **Correction 4 is finished.**
4. **After each merge:** `check_architecture.py --write-exceptions` in a commit of its own, `git rev-parse HEAD > ~/Development/app-platform-build/checks_base.txt` (what is agreed up to there), then
   `drop_unit.sh <name>`. After both: `merge_checks.sh <name> twatch_ultra twatchs3 tlora_pager`, about an hour. Expected picture differences: `monitor-3`, `sensor-0`, and Settings with
   the new Steps row.
5. **The watch** (runs 0af1c93a = fdae7d3): ask the user to wake and connect it, look at the slot with `GET /api/ota`, flash, compare `fw` in `/api/caps`. To try there:
   - BLE Scanner: a filled list goes dark after the display timeout and is lit again by a touch.
   - Low battery without an empty battery: a throwaway build with `LOW_BELOW_MV` 4250 and `GOOD_ABOVE_MV` 4300. Unplug: after about 30 s the page and one vibration. "Not now": it comes back
     after 5 minutes. Plug in: it goes. An alarm over it: "Stop" can be reached. Let it count down: the watch is off. Then the normal build again.
   - Steps: the switch is on; 50 steps with the display on, 100 in the dark; off shows "--"; past midnight asleep; a restart; Sensor shows values after a sleep with the counter off. Read
     "steps: counting", "steps: the first report came after N ms, total 0" and "steps: queue read in ..." in `/api/logs`. Without the second line the sensor is silent.
   - Battery: two nights lying on the table with the same settings, counter on and off, `percent` and `mv` from `GET /api/monitor` before and after. It decides whether "on" stays the default.
6. **`unit/hold-standstill`: a standstill does not count as a hold.** Before, a standstill of more than 0.8 s during a swipe over "Restart" or "Power off" restarted the watch. Now a gap between two
   reports of the touch counts for 200 ms at most. One review, nothing serious. For the watch: how long its slowest frames are during a hold (above 200 ms the hold takes longer), the look of the
   fill, a long press from the desktop's Screen app, and the encoder of the pager.
7. **Correction 4:** the real cards, colours, fonts, pages and the signal row from `ui_tools.cpp`, `ui_theme.cpp`, `ui_signal_row.cpp`, `ui_navigation.cpp` and `ui_watch_pages.cpp` into
   `ui_kit/`. The tests with LVGL then use the real ones; pictures before and after are the same. **Correction 5:** a folder for the wiring, `WatchStage` out of `ui_main.cpp`, and the unused parts of
   the contract go (`ButtonHandler`, `AppButton`; `AppContext::installed` stays, because Help needs it). The user asked on 2026-12-28 for the clean-up before M5. **Correction 5 is merged** (`unit/wiring`, 4e0ffff, brief in `briefs/wiring.md`): `wiring/` connects the parts at the start, `shell/watch_stage.*` has the stage of the open app with tests, `RingPageParts` has 7 members instead of 11. One review, nothing serious.
8. **M5** was started by the user on 2026-12-28. **Merged: `unit/m5-steps-app`** (31497f2): the app Steps with today and the last seven days, last in the list, group Sensors. `services/steps/kept_days.*` keeps eight days,
   one of them spare. The review found one serious fault (wrong dates could cost today's count), fixed with tests. Limits are in the header: several wrong dates in a row can cost an older day; steps on a wrong date in the future
   wait for that day; older firmware does not read the new `steps.json` and starts today at 0. LVGL 823 on both versions, Ultra 4,646,245 / 115,448.
   **Merged: `unit/m5-timer`** (a9e2641): Timer in `apps/timer/`, `ui_watch_timer.cpp` is gone. New for a person: started from a scrolled page it shows the whole ring; the ring follows a change of the theme; "Not enough
   memory" instead of missing recent lengths. A length that could not be saved is still not said. Nothing of it was tried on a watch. LVGL 846 on both versions before the merge with Steps.
   **Merged: `unit/m5-sd-card`, step 1** (391ea5b): `services/storage/` mounts the card in steps, sees at once that it was taken out, and measures its speed without touching a person's file; the web server and the old page
   use it. Two reviews, nothing serious left; 42 planted faults noticed. **For the watch, when a card is at hand** (the user had none on 2026-12-29): the time of one mount step with a good and a dead card, a short tap during
   it, the speed test with hundreds of files in the root and on a nearly full card, a bus that is busy for over 100 ms, the bus speed shown, pulling the card during a test, unmount and light sleep.
   **Full check of Steps, Timer and step 1 of SD Card** (`main/checks/timer+steps+storage`, 32f299a, 2026-12-29): all passed, seven pictures differ as expected (monitor-3, sensor-0, settings-1, help-0 by 10 pixels, sd-card-0, and
   steps-0 and sd-card-1 without an older one). `steps_screen` failed once and passed twice when repeated on the same program: it asked one second before midnight; it asks 15 s before now.
   **Merged: `unit/m5-alarm`** (639f992): Alarm in `apps/alarm/`; `ui_watch_alarm.cpp` and `ui_watch_clock_parts.*` are gone. New for a person: a running snooze is shown above the list with the time it rings again, and a round
   button cancels it; a change, a switch off or a deletion of that alarm ends the snooze, and it is said; a "Once" alarm is off after it rang, also on an open page; a new time switches the alarm on; a change that was not saved is
   said. One review, nothing serious; 24 planted faults noticed, 40 random walks against a model without a difference. LVGL 907 on both versions, Ultra 4,659,725 / 115,080. **For the watch:** rings and snoozes on time out of
   light sleep with the app open and dark, the cancel button (72 px), the two-line toast (1.4 s), scrolling with four alarms and the pill, how long the screen stands still while a change is saved.
   **Merged: `unit/m5-help`** (de3c823): Help in `apps/help/`; `ui_help.cpp` is gone. New for a person: dark cards of the theme, one page that scrolls as a whole, "Not enough memory to show all apps."; 23 summaries and ten texts
   of the web help now say what the app really does; a tap on the steps or calories corner of the watch face opens Steps. One review, nothing serious; 19 planted faults noticed. LVGL 918 on both versions, Ultra 4,659,921 / 115,056.
   Pictures: `help-0` differs and `help-1` to `help-10` are new, as expected. **For the watch:** the corners by finger, scrolling through Help.
   **Merged: `unit/sensor-signal`** (069fda2): the watch counted no steps; the cause is under "Known problems". One review: the pager did not compile, repaired; nothing else serious. LVGL 918 on both versions, 34 planted faults noticed,
   firmware for the three boards: Ultra 4,666,697 / 115,088, pager 3,350,353 / 97,404, S3 2,978,477 / 79,432. Seen on the watch with a throwaway build of the repair (2026-12-29, 21:45): the sensor answers, the first report comes after 20 ms,
   the signal line goes low. The user walked with that build the same evening: "step sensor works great" (no number noted). **Not seen yet:** a walk in the dark counted against a known number, Sensor after a light sleep with the step counter off. Sensor still follows a tilt after a minute with the display dark (the user, same evening). For SensorLib's makers: `bhy2_get_fifo_ctrl()` needs 20 bytes where it and the data sheet have 16; on `BHY2_E_BUFFER` the driver should empty the status channel.
   **Merged: `unit/m5-sd-card`, step 2** (d9e9797): SD Card in `apps/sd-card/`; `ui_sdcard.cpp` is gone. New for a person: free space, one button that mounts, tests or stops, a bar for progress, what went wrong; a card that is out is
   seen after about a second, and one fault of the bus no longer takes a card in use for gone. Three reviews; the serious fault (the desktop's test route took a card out after one look) is repaired. LVGL 960 on both versions, scene 27, API 768,
   UI 244; Ultra 4,665,337 / 114,976, pager 3,349,469 / 97,300, S3 2,983,029 / 79,504. Pictures: `sd-card-0` to `sd-card-2`. Accepted: a quick back swipe while a dead card is tried is often missed (about 2.4 s, a guess).
   **Merged: `unit/m5-display-test`** (6e4542b0): an app hears BOOT and Power through its description (change 9), and Display Test in `apps/display-test/` is the first; `ui_display_test.cpp` is gone. An app under a cover (ring page, power menu, low
   battery, a message, the clock page) or while a passkey waits for BOOT hears no button, and none for half a second after. Two reviews, nothing serious; 34 planted faults of the reviewer and the author noticed after the repairs. LVGL 958 on 9.6.
   On the pager Backspace leaves the app too. Its web tests, pictures and firmware run in the full check. **For the watch:** click, double click and long press of BOOT, a click of Power, a passkey approval with `twatch_ultra_fido`.
   **Full check of Alarm, Help, the step sensor, SD Card, Display Test and `unit/alarm-days`** (`main/checks/milestone-5-apps`, e95e29e7, 2026-12-30): all passed; LVGL 1002 on both versions, API 768 on the simulator and 451 on the mock, UI 244 and 254. 18 pictures
   differ as expected: monitor-3, sensor-0, settings-1, help-0 to help-10, sd-card-0 to sd-card-2, steps-0. In the first run presence-4 to presence-7 differed too, scrolled by another amount; a second run on the same program had them as before.
   For the watch: `device/run/milestone-5-apps-e95e29e7.bin`, MD5 f5f9219d; installed on the user's watch on 2026-12-30 at 07:33.
  **Merged: `unit/web-card-lock` with `unit/card-lock`** (32d8a50c, 2026-12-30): mounting and unmounting take the lock of the SPI bus with a limit, every web tool takes the board lock, and Scripts, Automation and the Authenticator save a file whole or not at all
  (`services/locked_files/`). The codes of the Authenticator moved to `services/one_time_codes/`. Several reviews, the last ones with nothing serious; the reviewer cut the power at every sector of a save and lost no file. On 658d9412, all rc 0: LVGL 1002 on both
  versions, API 776 on the simulator and 454 on the mock, UI 244 and 254, `app_leaks`, and four firmwares, `twatch_ultra_fido` too. What is repaired, and what to try with a card in the watch, is under "Known problems".
   **Merged: `unit/alarm-days`**, decided by the user on 2026-12-29: a "Once" alarm that is off comes on when it gets days, and it is said when it rings. The watch cannot tell "has rung" from "switched off by hand". One review, nothing serious.
   **Decided by the user on 2026-12-30** (`unit/alarm-says-when`): after every change of the days of an alarm that is on, also when the last one is taken away, the watch says when it rings next, and the new message takes the place of the old one. One that is off and stays off says nothing. Our choice, not the user's: a tap on the days it has already says nothing, as before. Long times are shown in days and hours, proposed by the coordinator, the user said "proceed" on 2026-12-30.

**On GitHub:** on 2026-12-28 the user asked to push and merge the state checked as `real-cards-1`; `dev` and `feat/app-platform` were both pushed at 243bdcc. Later that day `feat/app-platform` was pushed at eefa980 and at c6ad750; `dev` followed to c6ad750 on 2026-12-29 and to 32f299a the same day, to e95e29e7 on 2026-12-30 and to f4901cc8 the same day, each time with `feat/app-platform` at the same commit.

**Merged: `unit/m5-power`** (f5aff5f2, 2026-12-30): Power in `apps/power/`; `shell/leaving_watch.*` is the one way out of the watch for the app, the power menu and the low battery, `services/power/` knows the running work. Every way out asks for a hold; if an update,
a transfer or a recording runs, a question comes first. It is cancelled as soon as something covers it or the display goes dark: before, a double tap on Stop of an alarm over it switched the watch off. Without memory for the question a second hold goes through.
One review and two looks at the repairs, nothing serious. On 15d7dfbb: LVGL 1089 on both versions, three firmwares, nine scenes, all rc 0. `power.h` had a function `bit()`, a macro of Arduino.h: only the firmware build showed it, a host test does now.
**For the watch:** hold each of the three rows in the app and in the menu; the question during a recording, "Cancel" and "... anyway"; Sleep's last screen. Power off only with the user beside it.
Kept by the user after seeing the pictures: "Power stays".

**Full check of the end of milestone 5** (`main/checks/milestone-5-end`, f4901cc8, 2026-12-30): all passed; LVGL 1089 on both versions, API 777 on the simulator and 454 on the mock, UI 244 and 254. 19 pictures differ from the baseline as expected: the 18 of
`milestone-5-apps` and power-0. For the watch: `device/run/milestone-5-end-f4901cc8.bin`, MD5 f2858ed1; installed on the user's watch on 2026-12-30 at 17:03, it started and answers with that version.

**Decided on 2026-12-30, the look of Power on the Ultra** ("Yes do it"): the order Power off, Sleep, Restart in the app and in the menu; red, blue and orange icons on dark rows in both; in the question "Cancel" is the large button and "... anyway" is red text;
the app always shows "Hold to confirm"; Sleep's last screen has the pause symbol and says "Going to sleep...". The other boards keep their look and get the new text. Built in `unit/m5-power` together with the repairs of its review.

**Decided on 2026-12-29:** "Yes merge and push fully checked versions": a version that passed the full check goes into `dev` and to GitHub without asking; nothing unchecked, no force, no pull request. On 2026-12-29 the user said "proceed", taken as yes to the free space in SD Card and to a tap on the Steps or Calories corner of the watch face that opens Steps, as recommended. The user said yes to a small Steps app on 2026-12-28.

## Start here: the steps for the next session

**After milestone 5 (2026-12-30): start here.** Every `unit/*` branch is merged, no work folder is open, `dev` and GitHub are at f4901cc8. First, small units of their own:
- **Settings loses its changes** when the watch is ended from the power menu while Settings is open (measured; under "Known problems"). The user was told on 2026-12-30 that this comes first: save at each change.
- **Combine `feat/watch-ui-comfort`** (the user, 2026-12-30: "Yes do it"). It is the work of another session, in `~/Development/app-platform-build/watch-ui-comfort`: larger text and the title over the time, categories that can be arranged, one press of a button
  puts the display to sleep, up to five timers at once, and more; 9 commits on e95e29e7 up to 15064e17 (17:07), 133 files, not on GitHub under that name. First ask whether that session has finished and what it has tested; do not change its folder. Then a unit from
  `feat/app-platform` that merges it. Ten files were changed on both sides, among them `ui_main.cpp`, `hal_interface.cpp`, `src/LilyGoWatchUltra.cpp`, `shell/old_apps/tool_apps.cpp`, `shell/tests/app_table.h`. To look at by hand as well:
  one press of a button that darkens the display cancels an open "Power off now?" (that is wanted) and must not take the buttons from Display Test; the larger text in the rows and the question of Power, in Alarm's messages and in SD Card. Then an independent review of the
  merge and of what that session had not reviewed, new baseline pictures seen by the user, the full check, and only then `dev`.
- The desktop's pin `web_desktop_pin.h` is older than `web/` (4 of 24 checks of `web_desktop_test.mjs` fail): `web_build.py --rescue` and a new build at the next release.
- Seven web files send their answer with a mutex held; round corners of messages on small boards need more memory than is asked for; `is_known()` in `rings_in_s()`; `wiring/low_battery_wiring.cpp` decides without a test. All under "Known problems".
- `esp.sh` takes the port from `WATCH_PORT`; it was /dev/cu.usbmodem144101 on 2026-12-30.
Then M6: ask the user before it starts. The older steps follow.

1. Read this file, then in the plan "Must-have: structure and code rules" and "The app contract". Agents get
   [`app-platform/agent-rules.md`](app-platform/agent-rules.md) as their first reading.
2. Make sure no other session coordinates. Then look at what is open: `git worktree list`, `git branch --list 'unit/*'`, and "Now" below.
3. Outside this branch is only the unit under "Next steps": every `unit/*` branch of M1 to M4 is merged. `unit/device` holds only the serial logger's folder.
   The old copies of `unit/*` on GitHub are deleted.
4. **After milestone 4**: do "Next steps" above, read "Now", then ask the user the open questions. What is left on the watch is the list under "Now". Then waves 2 and 3 of section 7 of
   [`app-platform/briefs/contract-review.md`](app-platform/briefs/contract-review.md): Timer, Alarm and SD Card, then Display Test, Help
   and Power. What the contract names but does not exist yet is in the plan under "Not built yet"; a unit that builds a part
   removes its row.
5. [`app-platform/briefs/`](app-platform/briefs/) has one inventory per app,
   `group-*.md` with what a group shares and what can go at the same time, `HOW.md` with how they were made, and
   `watch-tests.md` with what to try on the watch. Paths in the briefs that start with `lifecycle/` are older than the move:
   pure blocks are in `core/lifecycle/`, the rest in `services/`.
6. A new Mac or an empty work folder: [`app-platform/scripts/`](app-platform/scripts/) has copies of the scripts that live in
   `~/Development/app-platform-build` (new unit, build, all checks after a merge, removing a merged unit, serial log). They contain
   that path. Both repositories are checked out side by side for each unit; LilyGoLib-PlatformIO needs its own `feat/app-platform`
   (2fd6496), otherwise nothing links. Only on the Mac: `baseline/` (the "before" pictures), `review-tests/` (the reviewers' programs),
   and `watch-backup/` (a copy of the watch with passwords: never commit or share it).

## Coordination since 2026-12-26

The coordinating session of the night ended at 00:18 without a network. Another one took over at 08:10 with new agents; no
work was lost. Decided by the user on 2026-12-26:

- A unit is merged into `feat/app-platform` without asking once it is tested and a review agent has cleared it.
- Work folders and branches of merged units may be removed (`drop_unit.sh`). Pushing still needs a question.
- The watch may be flashed at any time (the coordinator does it, not an agent), as long as no soak run is going on.
- The user gets a report by milestone every 10 minutes while agents run.

Agents and the coordinator read and write files below `~/Development/app-platform-build` and `/private/tmp` with shell
commands only: the Read, Edit and Write tools ask for a permission there, and that stops everything (it happened twice).
The commands are plain ones: zsh forms such as `${(f)...}`, process substitution and `eval` ask for a permission too.

New units reuse the work folders of merged ones, because only 5 GB of disk are free. Below 2.5 GB no new build starts.

Decided by the user on 2026-12-26 at 18:00: **WiFi, WiFi Analyzer and Wardrive pause the background scans** while they are open. Built for
WiFi and WiFi Analyzer. Not for Wardrive: its own scan goes through the worker that is paused, so it would log nothing. Its rewrite
in M4 can pause only the scans of others; the user knows. No other app pauses anything for now.

Question for the user: while the watch writes a new firmware image, an app that pauses the web desktop is refused; other transfers end.
Built that way. NES, LoRaWAN and Recorder could pause the web desktop if numbers from the watch show the need.

Decided by the user on 2026-12-26 at 11:05, all as recommended:

- **Other boards:** when a small app is rewritten, the T-Watch S3 and the pager get the same screen as the Ultra, as long as it works in
  their simulators.
- **Vibration:** "Play" vibrates even when vibration is off in Settings. The note names that setting only on the Ultra, the other boards
  have none (the coordinator, 2026-12-26).
- **Sensor:** "--" until the first value, and a message when the sensor is missing.
- **Alarm:** one whose minute was missed still rings up to 10 minutes late, except when a person has just set the clock.
- **Timer and alarm due together:** one rings after the other; a notice stays when nobody answers within 60 s.
- **Alarm page:** shows a running snooze and lets the person cancel it.
- **BLE Scanner, a small unit of its own after its merge:** the options survive a restart (`application/scan_options_store.h` is
  prepared for it); accented names are shown; the page says when only 24 of more devices are listed; "Seen: n adv" says what it
  counts; a desktop scan that fails says so instead of "0 found".

## Now

**After milestone 4 (2026-12-27): three more units, reviewed and merged.**

- `unit/missed-alarms` (0adbb83): an alarm whose minute passes during a restart rings up to 10 minutes late; a "Once" alarm that was missed leaves
  a notice. `settings.json` has with each alarm the minute after which it counts. Two reviews; the second ran 150,000 random lives
  with 1.1 million rings on a right clock: none silent, double or unexpected. The limits are under "Known problems".
- `unit/dark-apps` (fc31c80): an open app goes dark after the display timeout, what lights it presses nothing, and what has to be seen stays lit
  (`ScreenStaysOn` in `services/display/`). The dimmest level is 10 of 255 now, 0 only for "off", so the desktop shows another
  percentage for the same light (level 153: 58 %, was 60 %). Three reviews.
- `unit/lit-apps` (3549fc2): Authenticator and Compass stay lit (the user, 2026-12-27; no board built here has a magnetometer, so
  Compass is in no firmware). And a use after free, older than all three: "Powering off..." and "Restarting..." cleaned the screen while the
  timers of the shell went on with what was on it. The last screen is a new one now (`shell/last_screen.*`). It was found because `hold_rows`
  crashed once in the checks. The backtrace of that crash is lost, so that this was its cause is likely, not proven.

**On the watch (2026-12-27, build 84320d6): the user went through the steps by hand, "all good"**: a dark app and a touch, also during the fade; buttons
in the dark; Authenticator stays lit; the dimmest level can be read; an alarm over a dark app; an alarm whose minute passed while the watch was
off; "Play" in Vibration vibrates; the ball in Sensor follows. What is left, such as USB Disk with a computer, a Wi-Fi tag and "Set up from
phone", is in `review-tests/dark-apps-2/watch_steps.txt`.

**All checks on 3549fc2** (`main/checks/final-20261227/`) passed. Of the pictures only `monitor-3.png` and `sensor-0.png` differ, as decided. `presence-8.png`
was missing once; three repeats had it.

**In work:** see "Next steps".

**The architecture was reviewed on 2026-12-27** by an agent that wrote none of it (`review-tests/architecture-20261227/report.md`). Inside the new folders
the rules are kept, with BLE Scanner as the exception; `ui_kit/` is separate only by its headers; the structure check noticed 8 of 24 small violations.
Decided by the user: all five corrections. In this order: `unit/stricter-checks` (merged; it notices 18 of the 24 now), `unit/ble-scanner-rules` (merged: nothing is drawn in the dark, and
the rows stay when there is no memory for new ones; still to try on the watch: a filled list goes dark and is lit again by a touch), these documents, the
real cards and colours into `ui_kit/`, a folder for the wiring. The last two come before milestone 5. Brief: `briefs/corrections-20261227.md`.

**`dev` has all of this** since 2026-12-27, merged at the user's word and pushed with `feat/app-platform` (b0db562, both repositories). Work goes on in `feat/app-platform`.

**Milestone 4 is finished (2026-12-27).** Its units, each reviewed by an agent that did not write it:

- `unit/haptics` (9ad0269): `services/haptics` with one public header; every vibration of the firmware goes through it.
- `unit/core-parts` (a3f0505), B1: background tasks with one limit for a whole closing, `core/time` (clock, elapsed time, timed wait), typed
  buffers, `core/app/app_code.h`, and a structure check that asks for the contract.
- `unit/web-faults` (f9fa9e9): the desktop's Wi-Fi scan lists its networks and says how it ended; a firmware upload starts only after
  "commit" (`services/firmware_update/`). Not on the watch yet: the steps are under "Open checks".
- `unit/clock` (b7420b1), B3: `services/clock` (stopwatch, timer, alarms, ringing) and the ring page in `shell/`. An alarm whose minute was
  missed rings up to 10 minutes late; what is due together rings one after the other; a ring nobody answers leaves a notice; no second
  ring within two minutes when the clock is put right by a little.
- `unit/ui-parts` (bc2e9ce), first half of B2: sub-pages that tell their owner once, timers and objects that go with their owner, labels,
  pills, round button, digit cells, toast, feedback.
- `unit/stopwatch` (fdce8dc): Stopwatch on `services/clock`, for the Ultra only. From 100 hours on it shows "100 h 12:34.56". On the T-Watch S3
  the digits do not fit; on the pager the encoder does not reach round buttons.
- `unit/motion-sensor` (e2b1a63): `services/motion` and Sensor for the Ultra and the pager. The T-Watch S3 measures no rotation and keeps its
  old screen. In `sensor-0.png` the dial is 1 px and the numbers are 2 px further left than before: the column keeps the width of the widest
  number, so nothing moves while the watch is tilted.
- `unit/level-page` and `unit/vibration` (e12bc55, 6c9906c): the page with a bar, a number, plus and minus, which says when it is let go; and
  Vibration on it, with one look for all boards. The bar vibrates once, when it is let go; plus and minus do after a hold, a tap as before.
- `unit/ui-parts-2` (8eb884c), second half of B2: message box, wheels, a row that opens a page, the hint of a hold as a toast. Eight old apps
  close when there is no memory for their message. What a key holds hears the end of its press when a message comes.
- `unit/key-holder` (e15cea2), from a second full review of the level page and of the last fix: a message that opens in an event of the encoder or
  a key now stops LVGL's work on the control below, which could be deleted by then. No app reached that.
- **All checks on e15cea2** (`main/checks/milestone-4-final/`): passed: host tests, LVGL 527, API 746 on the simulator
  and 450 on the mock, UI 244 and 254, no app leaks, firmware for all three boards (T-Watch S3: 2,895,769 bytes of flash, 78,840 of RAM).
  Of the pictures only `monitor-3.png` and `sensor-0.png` differ, as decided. The Ultra firmware for the run on the watch is
  `device/run/milestone-4-e15cea2.bin`.

**The closing look at the first three apps.**

- **Size.** Without tests: Vibration 110 lines, Sensor 367, Stopwatch 368. The review of the contract asked for Vibration below about 200, so change 5
  holds. All of M4 costs the Ultra 39,432 bytes of flash and 496 bytes of static RAM. The S3 and the pager grew more, because
  Vibration is the first there with the large fonts of `ui_number_font()` (92 KB) and, on the S3, `ui_symbol_font()` (41 KB). That
  is paid once; the S3 is at 46.0 % and the pager at 51.8 %.
- **Closing.** All three leave no page, timer or memory behind in the simulator (`app_leaks`).
- **Reviews.** The serious findings in the shared UI parts were lifetimes: a listener or a page that goes while LVGL is still in its callback.
  One came in with the fix of another. So a part of `ui_kit` that calls a listener gets a random test over all orders and deliberate faults from the start. The
  second review showed why: the unit's own tests noticed 12 of 22 faults, now 20; the other two have no effect.
- One finding was confirmed by the coordinator from reading only and was wrong: the code was never reached. Check that a path runs first.

**Milestone 4 on the watch, 2026-12-27** (measuring build of 7cdfa90, Wi-Fi weak at -86 dBm):

- The desktop's Wi-Fi scan listed networks 5 of 5 times, after 6.5 to 9.3 s. WiFi Analyzer opened during a scan 9 times: 6 times the desktop said
  "stopped" and kept its last list, 3 times the scan had just ended. The app lists networks.
- Firmware upload: without a commit the watch keeps its slot, also after a restart; cut off half-way it says so and the next one works; a
  commit starts the other slot. 94 to 98 s for 4.6 MB, once 322 s on the weak Wi-Fi.
- **Roll back** is refused after the first upload that follows a flash over USB, because such an image is never marked as one that has worked, as
  `next-step-ota-rollback.md` expected. From the second upload on it works.
- Stopwatch runs on while its app is closed. Sensor shows values at once. Stopwatch, Sensor and Vibration leave no memory behind.
- Not tried: what needs hands (does it vibrate, does the ball follow the watch), light sleep, alarms.
- `http://watch.local` takes 5 s to look up on this Mac, because it asks for an IPv6 address first. A check with a shorter limit
  says "asleep" when the watch is awake: use `curl -4` or the address.
- The watch runs from `app0` again, flashed over USB at 16:33 with fdae7d3 (normal build, the code of 3549fc2). End each flash over USB with
  `--before default_reset --after hard_reset chip_id`: without it the chip stayed in its bootloader. `fw` in `/api/caps` is
  the start of the MD5 of the whole `firmware.bin`.

Decided by the user on 2026-12-27, all as recommended:

- **Dark apps:** an open app goes dark after the display timeout. `unit/dark-apps`; what an app sees of it is in
  `next-step-sd-apps-and-memory.md`, "After the display timeout an app is dark, not asleep".
- **An alarm whose minute passes during a restart** rings up to 10 minutes late, as one missed in sleep does. `unit/missed-alarms`.
- **A "Once" alarm missed by more than 10 minutes** leaves a notice. It stays on and rings the next day, as before. `unit/missed-alarms`.
- **Sensor on the T-Watch S3** keeps its old screen for now, because the S3 measures no rotation.
- **Vibration on the pager** keeps its 116 clicks from effect 1 to 117.

### Milestone 3

**Milestone 3 is finished (2026-12-26).** Its last three units, each reviewed by an agent that did not write it:

- `unit/contract-text`: **merged** (01dc7d9) after two full reviews and a check of the last fixes. The contract says what the two
  pilots taught, and what is not built yet stands in one table. `apps/ble-scanner` is `apps/ble-scan` with the namespace `ble_scan`,
  and QR Code has the namespace `qr_code`. The structure check follows the table of boundaries, 25 tests. A trial app written only from
  the text (Vibration) passes its LVGL tests on both versions; the patch is in `review-tests/contract-text/`.
- `unit/ble-flaws`: **merged** (3ce64c1) after one review without a serious finding; its six small points are fixed. The options are in
  `config/ble-scan.json` and survive a restart. Accented names are shown ("Küche"; "Kuche" on the S3 and the pager, whose font has no
  accents; "?" for a letter nobody can show). "Only 24 of 30 named devices listed." "Seen" says "3 scans, 5s ago". A scan that was cut off
  says "Scan interrupted.", also after a reset of the chip or when its end never comes. The desktop says when a scan failed or an app on
  the watch ended it, and keeps the last whole list (`outcome` in `docs/web-api.md`). Tests in `review-tests/ble-flaws/`.
- `unit/lwip-revival`: **merged** (b0ef6c3) after one review without a serious finding. While the web server runs, lwIP's task is asked every
  200 ms to deliver messages it has forgotten (`services/web_desktop/esp/loopback_revival.h`). The log says when that happened:
  "[web] lwIP had forgotten a message to the server: revived, about N since the watch started".
- **All checks on the finished milestone 3** (3ce64c1, `main/checks/milestone-3/`) passed: host tests, LVGL 155 on both versions, API 732 on
  the simulator and 438 on the mock, UI 240 and 239, no app leaks, firmware for all three boards (T-Watch S3: 2,720,609 bytes of flash,
  77,992 of RAM). 91 of 92 pictures are equal; `monitor-3.png` differs by the "Memory" row, as decided.
- **Watch, 2026-12-26 evening, signal -80 to -89 dBm.** Milestone 2 (179c3e2, measuring build), nearly all of
  [`watch-tests.md`](app-platform/briefs/watch-tests.md), no crash and no failed request for memory:
  BLE Scanner opened 5 of 5 times during a slow download (the server stopped in about 420 ms, the download broke off), with a client that
  reads no events (113 to 117 ms), with half a request left open (about 420 ms) and with the screen mirrored (up to 150 ms). 20 openings in
  a row: none refused, memory the same. During a firmware upload it is refused with the reason, and the upload finishes. A desktop scan
  is taken over by the app. WiFi and WiFi Analyzer list networks and open beside Sentinel. WiFi Analyzer opened 10 of 10 times in the
  middle of a desktop Wi-Fi scan (1.5 to 4.6 s after the request). Desktop music stops for Player and Recorder at the first try and plays
  on under Music Eyes and BLE Scanner. The clock set by an hour during a scan does not change its length.
- **Milestone 3 on the watch** (3ce64c1): starts without an error, 90 KB of internal RAM free after the start, as before. An option of BLE
  Scanner tapped on the watch survives a restart. A desktop scan says "complete", or "stopped" when the app takes over, and then keeps
  the last list. Three bursts of 160,000 UDP packets in 15 s: the web server is back within 2 s and stops in 114 ms; the timer for lwIP had
  nothing to revive. **The normal build of 3ce64c1, which sleeps, is on the watch now** (version id 27a11fe9). ELF files:
  `device/run/milestone-3-3ce64c1.elf` and `-perf.elf`. The serial logger is stopped: with a build that sleeps it would open
  the port again and again, and each time restarts the watch. Start it with `~/.platformio/penv/bin/python`; the plain `python3` has no `serial`.
- **Before a flash over USB look at the slot** (`GET /api/ota`). `pio run -t nobuild -t upload` writes only `app0`. If the watch runs from
  `app1`, it goes on with the old firmware. Then write `boot_app0.bin` to 0xe000, and compare the version id in `/api/caps`.

**Milestones 1 and 2**

- `unit/hold`: merged (41cc272), all checks after the merge passed: host tests, API and UI tests on the simulator and the
  mock, 92 of 92 screenshots equal, watch build. What only the watch can show is under "Open checks".
- `unit/memory`: merged (cb05865) after four reviews, all checks after the merge passed: host, API and UI tests, 92 of 92
  screenshots equal, watch build. The reviewers' tests are in `review-tests/memory/`.
- `unit/monitor`: **merged** (16ed6ec), with the last commits of `unit/contract` (92df2d3). Checks after both merges, in
  `main/checks/contract-followups+monitor/`: host and LVGL tests, API tests, UI test on the mock and watch build pass. One
  screenshot differs, `monitor-3`, by the new "Memory" row of the plan. The UI test on the simulator passed twice and failed
  twice, at another place each time: it clicks before the app has drawn its button. Being fixed with `unit/test-tools`.
- `unit/web-log`: merged (13ffdb4): the last 200 lines of the web log in one block of PSRAM, 17,600 bytes. Reviewed,
  its three minor findings fixed and checked by the coordinator. All checks after the merge passed: host,
  API and UI tests, 92 of 92 screenshots equal, watch build (4,456,005 bytes of flash, 114,592 of RAM). Only
  `hold_rows_test.mjs` failed one of its checks once ("Power off: ready for a hold after a swipe: the screen changed") and
  then passed three times, twice of them on an equally busy Mac: cause unknown, look into it if it happens again. The reviewer's probes are in `review-tests/web-log/`.
- `unit/contract`: **merged** (dc8885b, up to 3d8035f). Checks after the merge, in `main/checks/contract/`: host and LVGL
  tests, API and UI tests on simulator and mock pass, watch and pager builds done. Two tests were corrected: the API
  test expected ids in the log, and the UI test sent Presence its frames before sensing had started (4 failures once, on a
  very busy Mac). Five screenshots differ, all by decision: BLE Scanner, Sensor, and the title of WiFi Sniffer. They are the
  new "before" pictures, the old ones are in `baseline/screens-before-contract/`. Its last serious finding, closing an app while PSRAM is used up, is not solved in it on
  purpose: LVGL needs memory for that in many places, and one refused request restarts the watch. **Decided:** the shell
  holds 64 KB of PSRAM while an app is open and frees it as the first step of closing (LVGL allocates with `ps_malloc` on
  the watch). The worst case the reviewer could build takes 15.8 KB, an ordinary page 1.3 KB. Built in `unit/app-memory`.
  The follow-ups of its last review (ef65e25, 6279b47: a card that escapes its page, a key tapped after its field is gone,
  small points) are read by the coordinator and come in with `unit/qr-code`. Tests of the
  reviewers are in `review-tests/contract/`.
- `unit/app-memory`: **merged** (5e45170, up to 3485e8a): declared buffers and declared need, allocated after the resources are taken, freed after the page is
  deleted; 64 KB kept back for closing; and an app opens only with 64 KB of room for its page. All seven findings of the
  review of 426c89d are fixed (b616303), and `feat/app-platform` is merged into it (3485e8a): host tests, 82 LVGL tests on both
  versions, API 572 on the simulator and 430 on the mock pass. The same reviewer checked what is new since 426c89d:
  nothing serious; a small commit with two corrections follows with the next pair. Tests in `review-tests/app-memory/`.
- `unit/owners` and `unit/lock-break`: **merged** on 2026-12-26 (c8bfa4d), folders removed. One owner at a time for microphone, speaker and
  LoRa radio, and a web server stop that neither hangs nor waits without a limit. Owners had one review, lock-break three; nothing
  serious is left. The design of owners: the watch app wins, the desktop is asked to let go first (a recording is saved, music stops,
  LoRa goes to standby). **Decided by the user on 2026-12-25:** a desktop recording wins over opening Mic, which is then refused; the
  same for Music Eyes. Recorder and Walkie end the recording. If the part is not free, the app is refused with the usual notice.
  Alarms and other short sounds claim nothing. All merge checks passed for it and BLE Scanner together
  (`main/checks/lock-break+ble-scanner/`): API 654 on the simulator and 433 on the mock, UI 231 and 229, firmware for all three
  boards; `monitor-3.png` differs, as before. The tests of the reviewers are in `review-tests/lock-break/`.
- `unit/qr-code`: **merged** (1c433ca) with the follow-ups of `unit/contract`, two reviews, read by the coordinator. All
  checks for it and `unit/app-memory` together passed, with watch and pager (`main/checks/qr-code+app-memory/`). One picture,
  Scripts, was shifted to the side once and equal in six repeats: probably a late back swipe of the app before it.
- `unit/test-tools`: merged on 2026-12-26 (6d1302f), all merge checks passed (`main/checks/test-tools/`), folder removed. The UI test on
  the simulator passed at the first try. `music-eyes-12.png` was missing once and came with the repeat: timing.
- `unit/other-boards`: the S3 and pager simulators did not link since `unit/monitor`; fixed, checks running. The pager firmware was
  not hit. `merge_checks.sh` builds all three simulators from now on.
- **Contract review of M3: done, `docs/app-platform/briefs/contract-review.md`** (exact wordings, order of M4, questions).
  First wave of M4: Vibration, Sensor, Stopwatch.
- `unit/soak-wait`: **merged** (7b21b8c). `settle_ms` holds for one soak run and goes back afterwards; `-nan` is refused; the test scripts
  need `--url`, since one ran against the mock of another session.
- `unit/ble-scanner`: **merged** on 2026-12-26 (f18989d) after two reviews, folder removed. `services/bluetooth_scan/` owns NimBLE's one
  scanner for the app, the desktop and Sentinel; `services/kept_until_restart/` keeps small options of apps without statics. The
  watch build is 13 KB smaller. An app whose tests include `<thread>` runs under the thread sanitizer without being named. Not
  compared with the old app: a filled list on the S3 and the pager. Tests of the reviewers in `review-tests/ble-scanner/`.
- `unit/exclusive-mode`: **merged** (e2c08e2) after one review without a serious finding; its six small points are fixed. One entry in the
  app's resource list names the services that pause; order: scans, audio, web desktop, Wi-Fi, and back in reverse. A pause ends a
  Bluetooth scan of the desktop or Sentinel by a question `scan_and_wait()` asks every 100 ms; the UI waits 0.5 s at most, then the
  app is refused. The web server stops before Wi-Fi goes down, so a server that hangs now refuses today's Bluetooth apps too. A
  firmware upload refuses such an app. It also mends a fault that came with `unit/owners`: stopping music kept the board lock, so an
  app that needs the speaker was refused at the first try while the desktop played.
- `unit/leak-count`: **merged** (ae82904). The API test counts LVGL blocks after every app and fails on a leak;
  `tools/app_leaks_test.mjs` opens 36 apps, no leak. The UI test has a time limit.
- `unit/scan-pause`: **merged** (f207068), reviewed. WiFi and WiFi Analyzer have a resource list of their own, `wifi_list_app_resources`.
- `unit/m2-move`: **merged** (230f96b), reviewed: 139 files moved by a script, the code is the same, no test and no compiled file is gone.
  What needs the web server or the old UI stays directly in `examples/factory/` until those move.
- **All checks on the finished milestone 2** (230f96b, `main/checks/milestone-2/`) passed: host tests, LVGL 148 on both versions, API 732 on
  the simulator and 433 on the mock, UI 240 and 233, no app leaks, firmware for all three boards (T-Watch S3: 2,714,017 bytes of flash,
  77,968 of RAM). 91 of 92 pictures are equal; `monitor-3.png` differs by the new "Memory" row, as decided.
- The tests of the reviewers are in `review-tests/` (`exclusive-mode/`, `leak-count/`, `owners/`, `lock-break/`).
- **Watch, 2026-12-26 20:37:** the measuring build of milestone 2 (179c3e2) started without an error and joined Wi-Fi at the first try.
- `unit/wifi` and `unit/idle-stack`: merged on 2026-12-26 (9b0e25d), all merge checks passed (`main/checks/wifi+idle-stack/`; the UI
  test on the simulator failed once with the known early click in Airspace and passed when repeated). Folder of `unit/wifi` removed;
  `idle-stack/` stays until the soak run ends, because the serial logger runs from it. Neither merged build was on the watch yet.
- `unit/other-boards`: merged on 2026-12-26 (b448630): the simulators and the firmware of the S3 and the pager link again. All merge
  checks passed (`main/checks/other-boards/`), also the pager firmware. `order_restart` and `hold_rows` failed and the UI test on the
  mock hung on the first try, while the Mac had no free network ports left (EADDRNOTAVAIL, thousands of server stops ran beside
  them); each passed when repeated.
- `unit/sim-memory`: merged on 2026-12-26 (5630458, LilyGoLib-PlatformIO 2fd6496) after one review. All merge checks passed on the first
  try (`main/checks/sim-memory/`), firmware size unchanged. No app leaks LVGL blocks today: 36 apps, 6 openings
  each; Mic left out, its error screen has no way back.
- **Soak run on the watch, finished on 2026-12-26 at 12:40: the baseline of M1.** All 39 planned apps, 20 rounds each, in two builds with
  the measuring flag; no crash since the idle tasks have 2 KB of stack, no opening refused or failed. Free internal RAM after an
  app is closed against before, in bytes: in the last round between -352 (QR Code) and +144, so nothing keeps growing. Worst single
  round: GNSS -16760 (it keeps a 16 KB block for some seconds, see the first watch run below), Track Log -2276, Display Test -2188,
  Timer -2144, QR Code -2056, BLE Scanner -1004, all others above -550. These five are over the script's limit of 1024 and were
  back near zero in the last round. Least free stack after 2 hours: idle tasks 1092 and 1200 of 2048, web server 1788, UI 6988. Results:
  `device/run/soak-20261226-2-end.json`, `soak-rest-quiet.json`, `soak-rest-radio-and-sound.json`. Not in the run: apps that
  attack networks.
- Merging `unit/contract`: the conflicts with the memory tracking are solved in the merge commit of `unit/app-memory`.
  Files of `services/` that need the watch or the simulator go one folder deeper (`esp/`, `sim/`, `hal/`).
- Decided for `unit/contract`: `app_list.cpp` has one line per app and no `#if`; the structure rules are not loosened.
- `~/Development/app-platform-build/merge_checks.sh <name> [env...]` runs all checks of the merged branch, results in
  `main/checks/<name>/`. The screenshot run ends with "STUCK Mic": the known fault of Mic, which is last on purpose.

Next, in this order:

1. What is left to try on the watch, see "Now".
2. The next wave: M5, when the user starts it.
3. A reserve for exceptions, 1 KB of internal RAM: `-Wl,--defsym=__cxx_eh_arena_size_get=exception_pool_size` in the
   build settings with a function that returns 1024 (`--wrap` links but does nothing), and `abi::__cxa_get_globals()`
   once at the start of the UI task and the web server tasks. Only linked so far; try it on the watch with memory used up.
4. Before the next release: `web_desktop_pin.h` holds an old checksum of the web desktop's files, so `web_desktop_test.mjs` fails 4 of 24
   checks. Older than these units; renew it when the files are published.

## Rules for the work

- Read the plan first: "Must-have: structure and code rules" and "The app contract" are requirements.
- Nothing is committed to `dev` directly; it gets `feat/app-platform` when the user says so. Merge `dev` into `feat/app-platform` between groups, when both are green. Leave the
  main checkouts and the worktrees and branches of other sessions alone.
- Ask the user before pushing. Only the coordinator flashes or resets the watch. No pull request.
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
- Merges are checked in pairs, to save time (the user, 2026-12-25): two units that are ready are merged one after the other,
  with the structure check and the LVGL tests in between, then all checks run once for both. No build for the watch before a
  merge; there is always one after it. If a check fails, find out first which of the two it was.
- Runs that compile many tests take turns: `lockf -k ~/Development/app-platform-build/checks.lock <command>`.
- After each pair of merges: structure check, host tests, watch and simulator builds, API and UI tests, screenshot comparison.
  The pager is built after each group. At most three app agents at a time, and none in parallel for the pilots.
- No SD card is available: use a fresh test card folder in the simulator. Anything that needs the watch or a real card
  goes to "Open checks", not to "Done".
- Stop and report after step 3. Steps 4 to 8 are not part of this work.

## Progress

| Step | Unit | State |
|---|---|---|
| 1 | C++17 on the watch and in the simulator | Done. Starts on the watch and opens apps, 2026-12-25 |
| 1 | Structure check, `tools/check_architecture.py` | Done; 375 exceptions, 20 of them with the rules added on 2026-12-26 and 44 with those of 2026-12-27 (old code that the check did not see before) |
| 1 | "Before" screenshots | Done, see below |
| 1 | Memory tracking | Done, 2026-12-25. Real shortage, FAT and light sleep are only testable on the watch |
| 1 | Web log out of internal RAM | Done, 2026-12-25. The saving in internal RAM is only measurable on the watch |
| 1 | Monitor screens for memory | Done, 2026-12-26 |
| 1 | Full soak run on the watch, as the baseline | Done, 2026-12-26 |
| 2 | App contract: interfaces in `core/app/` | Done |
| 2 | Registry, shell, adapter, ids | Done |
| 2 | Declared buffers and need | Done |
| 2 | One owner per shared part | Done, 2026-12-26 |
| 2 | Web server stop without a hang | Done, 2026-12-26. Run on the watch |
| 2 | Exclusive mode | Done, 2026-12-26. WiFi and WiFi Analyzer use it. Run on the watch |
| 2 | `lifecycle/` below `core/` and `services/` | Done, 2026-12-26 |
| 3 | QR Code | Done |
| 3 | BLE Scanner | Done, 2026-12-26, with its old flaws. Run on the watch |
| 3 | Contract text after the pilots, names of the pilots | Done, 2026-12-26 |
| 3 | lwIP's forgotten messages | Done, 2026-12-26 |
| 3 | Haptics service | Done, 2026-12-26 |
| 3 | Background tasks, time, typed buffers | Done, 2026-12-27 |
| 3 | Desktop's Wi-Fi scan, firmware upload | Done, 2026-12-27. Not run on the watch yet |
| 3 | Clock service and ring page | Done, 2026-12-27. Not run on the watch yet |
| 3 | Shared UI parts, first half | Done, 2026-12-27 |
| 3 | Shared UI parts, second half | Done, 2026-12-27 |
| 3 | Stopwatch, Sensor, Vibration | Done, 2026-12-27. Not run on the watch yet |
| 3 | Low-battery warning, steps in the background | Done, 2026-12-28. Not run on the watch yet |
| 3 | The other apps | Open |

## Sizes

Bytes, as PlatformIO reports them at the end of a build.

| After | Watch flash | Watch static RAM | Pager flash | Pager static RAM |
|---|---:|---:|---:|---:|
| Start, e352bcd | 4,442,193 | 113,808 | 3,072,193 | 95,356 |
| C++17 | 4,439,037 | 113,808 | 3,071,481 | 95,356 |
| Press-and-hold fix, 41cc272 | 4,439,881 | 113,808 | not built | not built |
| Memory tracking, cb05865 | 4,455,525 | 114,600 | not built | not built |
| Web log, 13ffdb4 | 4,456,005 | 114,592 | not built | not built |
| App contract, dc8885b | 4,473,273 | 113,656 | 3,092,553 | 95,628 |
| QR Code and app memory, 5e45170 | 4,478,741 | 113,416 | 3,097,453 | 95,396 |
| Monitor, 500baf2 | 4,492,373 | 113,416 | not built | not built |
| Wi-Fi and idle task, 9b0e25d | 4,498,013 | 113,536 | not built | not built |
| Test tools, 6d1302f | 4,498,013 | 113,536 | 3,103,109 | 95,508 |
| BLE Scanner, f18989d | 4,484,969 | 113,464 | not built | not built |
| Owners and server stop, c8bfa4d | 4,505,345 | 114,152 | 3,113,793 | 95,836 |
| Milestone 2, 230f96b | 4,514,133 | 114,264 | 3,119,493 | 95,948 |
| Milestone 3, 3ce64c1 | 4,522,457 | 114,312 | 3,126,165 | 95,972 |
| Haptics and core parts, a3f0505 | 4,526,309 | 114,352 | 3,129,281 | 96,012 |
| Web faults and clock, b7420b1 | 4,541,301 | 114,904 | 3,139,761 | 96,748 |
| Shared UI parts, 49d12da | 4,548,073 | 114,912 | 3,142,077 | 96,764 |
| Stopwatch and Sensor, eb7755a | 4,552,657 | 114,792 | 3,145,013 | 96,724 |
| Milestone 4, e15cea2 | 4,561,889 | 114,808 | 3,256,469 | 96,724 |
| Dark apps, missed alarms, last screens, 3549fc2 | 4,573,645 | 115,056 | 3,262,997 | 96,916 |
| Low battery and steps, 7725966 | 4,637,881 | 115,304 | 3,326,449 | 97,148 |
| Hold fix, 9697584 | 4,638,245 | 115,304 | 3,326,473 | 97,148 |
| Real cards, first half, c422597 | 4,637,101 | 115,280 | 3,329,413 | 97,132 |
| Back swipe and wiring, eefa980 | 4,640,473 | 115,336 | 3,333,989 | 97,180 |
| Page and title bar, c6ad750 | 4,635,469 | 115,352 | 3,334,545 | 97,212 |
| Steps, Timer, SD Card step 1, 32f299a | 4,654,405 | 115,432 | 3,341,877 | 97,372 |
| Alarm, Help, SD Card, Display Test, step sensor, e95e29e7 | 4,679,321 | 115,064 | 3,362,261 | 97,404 |
| Card lock, Alarm messages, Power (end of milestone 5), f4901cc8 | 4,696,909 | 115,128 | 3,373,569 | 97,404 |

## Contract changes

- `create()` takes an `AppContext`, so declared buffers reach the app without static variables.
- `AppContext` also has an `AppCloser`, the only way for an app to ask to be closed, for example from its own button.
- `AppFrame` says whether the shell draws the title bar and page, or the app fills the screen.
- `icon` is an untyped LVGL image source, because `core/` does not know LVGL.
- An app or service that saves something new gets its own `config/<id>.json`, through `hw_config_read()` and `hw_config_write()` in
  `infrastructure/` or `hal/` (2026-12-26).
- The registry asks `is_available()` before it checks that a description is complete, so an app left out of the build keeps its line in `app_list.cpp` and needs no `create()`.
- Closing is specified as idempotent ("Closing an app: specification" in the plan): after a successful close, closing again does nothing.
- Closing properly is a duty of every app (rule 5 there), with tests. No Future and no function that waits for a close: decided by the user.

## Accepted changes to the look

- Sensor on the Ultra: the dial is 1 px and the numbers are 2 px further left. Vibration has the look of the Ultra on every board. Stopwatch
  shows "100 h 12:34.56" from 100 hours on.
- BLE Scanner: the texts named under "Now". "Scan interrupted." in place of "Bluetooth is off." for every scan that ended early while
  Bluetooth is on; "Bluetooth is off." stays for when it is. Decided by the user on 2026-12-26.
- Apps take their colour from the category in their description. Renamed apps fell back to the grey of "Tools", because
  the colour table used their old names. BLE Scanner is now blue and Sensor green in the coloured style; LoRa Hub, Walkie
  Talkie, IR Recorder and IR Player should change in the same way, not seen yet. Decided by the user on 2026-12-25. The "before"
  screenshots of BLE Scanner and Sensor are replaced.
- Every board shows the same app names, the ones the watch has. On boards without the watch UI 12 names change, for
  example BLE Scan to BLE Scanner, LoRa to LoRa Hub and IMU to Sensor. Old names must still lead to the app. Decided by
  the user on 2026-12-25.
- Short names under the icons of boards without the watch UI stand only where the full name does not fit, and are
  recognisable from it (list in `shell/app_grid_label.cpp` of `unit/contract`). Shown to the user on 2026-12-25, no objection.
- The title of an app's main page is its name in the app list, without exceptions, on the watch too: Microphone becomes
  Mic, NFC Reader becomes NFC, Wi-Fi Sniffer becomes WiFi Sniffer. Other boards: QRCode, SD Manager, IR Remote and
  Radio+WF become QR Code, Files, IR Send and Radio. Decided by the user on 2026-12-25. The "before" screenshots
  of WiFi Sniffer are replaced.

## Open checks

On the watch:

- Display Test: the colours of the panel, and a click and a long press of the real BOOT. On a watch with `twatch_ultra_fido`: approving a passkey with BOOT
  leaves the picture of Display Test as it is. `fido2_device.cpp` has no test for that.
- Colours of LoRa Hub and, where a board has them, Walkie Talkie, IR Recorder and IR Player.
- **The full soak run of 2026-12-26 did not finish: the watch crashed at 08:53**, in about the fifth opening of BLE Scanner,
  right after Wi-Fi was paused for Bluetooth: "Stack canary watchpoint triggered (IDLE0)" (measuring build of 9d3868c). It
  restarted by itself. App memory was not short. The idle task of core 0 ran over its stack, which is fixed at 1 KB in the
  prebuilt Arduino core. The same crash was seen on `dev` on 2026-12-25; `PSRAM_MALLOC_THRESHOLD` 4096 did not cure it
  (144 bytes free after a Bluetooth scan with 4096 as with 64). `unit/idle-stack` (merged) gives the idle tasks 2 KB by having the
  linker replace `vApplicationGetIdleTaskMemory`; the flag is set by `support/idle_task_stack.py` in LilyGoLib-PlatformIO, only
  for the factory app, and both repositories must be merged together. With it BLE Scanner opened 20 times without a crash and
  IDLE0 kept 1,160 bytes free (`idle_stack.mjs` in `device/`; more than 1024 proves the flag works). **The soak run was started
  again on 2026-12-26 at 09:05**, result in `device/run/soak-20261226-2.txt`; it runs on a build of 0867080, without `unit/wifi`. The run (`device/soak_all.sh`: 39 apps, 20 times each, without Evil Portal, Deauth Flood and Beacon Spam,
  about four hours), and then a normal build goes back on the watch.
- The first runs were made with a measuring build of `unit/memory` (f7c973f not included).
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

- `unit/lock-break`, **seen on 2026-12-26**, see "Now": a download of 20 MB from the desktop while BLE Scanner opens. Before, the watch could stand
  still there and restart after 20 s: read in the code and shown in the simulator, never seen on a watch. Now the app
  opens within about 1 s and the download breaks off. The serial line and `/api/logs` say after every stop
  "[web] the server stopped after … ms: requests …", with the time of each part. The same with a page that is open and
  idle, with the screen mirrored, and with a firmware upload (BLE Scanner is refused).

- `unit/exclusive-mode`: a Wi-Fi scan of the desktop ends when an app pauses the background scans, and the next scan works
  again. How long `esp_wifi_scan_stop()` takes is only known from the documentation.
- `unit/scan-pause`, **seen on 2026-12-26, 10 of 10 times**: start a Wi-Fi scan on the desktop and open WiFi Analyzer at once: it has to list networks. If the driver
  does not report the end of the stopped scan within 0.3 s, the app waits for it with "Scanning..." instead of scanning itself.
- `unit/ble-flaws`: a real reset of the chip, or Bluetooth switched off, during a scan. Real accented names. The S3 and the pager with more
  than 24 devices.
- `unit/lwip-revival`: the line "revived, about N" has never been seen on the watch; the burst of 172,800 packets came before this unit.
- Needs hands, a card or another board: web desktop off during a download and on again (5 times); phone setup with the server
  off; Scanner, BLE HID with a computer, Sentinel, Scanner; Recorder after a recording of the desktop (needs a card); real
  devices with the S3 and the pager.
- `unit/exclusive-mode`: audio paused while the desktop plays music and while a beep sounds. `/api/logs` has "audio worker
  exits for a pause" and its 16 KB are free before the app opens. The simulator has no player task.
- `unit/exclusive-mode`: the desktop is told before its connection goes: open BLE Scanner with the desktop open, its
  banner has to name the app at once. Whether the message leaves before the radio goes off is not known.
- `unit/exclusive-mode`: pausing the web desktop alone, once an app declares it. The simulator does it with a real
  server; on the watch the memory it gives back and the return with little memory are not measured.
- `unit/clock` and Stopwatch: it runs on through sleep and a closed app, and shows the right time at once when the display comes back.
- `unit/motion-sensor`: "--" only for a moment, the ball follows the watch without delay, the numbers stay in place while it is tilted, and
  Sensor works again after light sleep with the step counter off.
- `unit/sensor-signal`: the user saw it count while walking on 2026-12-29. Sensor still followed a tilt after a minute in the dark. Open: a known number of steps in the dark, Sensor after a light sleep with the step counter off, and the pager, on which nothing of it was run.
- `unit/vibration`: one vibration when the bar is let go, none while it moves; the effect survives a restart; "Play" vibrates with vibration off.
- `unit/ui-parts-2`, on a board with an encoder and with a real radio: push-to-talk of Walkie Talkie stops when a message comes up.
- `unit/clock`: how far the sleep timer of the watch is off over a night and over a weekend. It wakes the watch for an alarm. When it
  is more than 10 minutes late, the alarm does not ring (before: 1 minute). Set an alarm, leave the watch asleep, and compare.
- `unit/clock`: an alarm and the timer ring out of sleep and over a dark display. The simulator has no light sleep, and in an app its
  pictures did not show the dark display, with the old program neither.

With a real card: none yet.

## Review findings not fixed

- `unit/contract`: a lift record of the keyboard that outlives its page and names a card at an address used again: the card
  is not put back. Contrived, only in the reviewer's test.
- `unit/memory`: with no memory left at all, a `throw` anywhere in the firmware still restarts the watch, because the
  C++ runtime has no reserve for exceptions here. The unit avoids it by asking for room before its own work; the rest is
  a unit of its own (next list, 3). Another task can still take the memory between the question and the work.
- `unit/contract`: a bare widget whose style gives it a layer only once it is no longer pressed makes LVGL ask for memory
  once while the page lets go. Seen in a contrived test of the reviewer, the cause is read in LVGL's code and not
  traced; no app that does this is known. Left as it is, because it needs such a style on a pressed widget at that very moment.

## Known problems found on the way

- For the next release: `web_desktop_pin.h` is older than `web/`, so the watch refuses the desktop's ZIP that it downloads (`web_desktop_test`: 4 of 24 fail; `merge_checks.sh` does not run it). `web_build.py --rescue` and a new build first.
- Older than `unit/m5-help`, read in the code: a sideways swipe on the watch face that begins on a corner opens the corner's app, as `face_touch_cb()` in `ui_watch_face.cpp` takes only a vertical movement for a drag.
- Simulators with LVGL 9.5 only: `lv_obj_class_create_obj()` crashes when the parent's list of children gets no memory. The watch has 9.6. One test of Help is skipped on 9.5 for it.
- Help's words about Monitor name memory on every board, but the S3 and the pager show none there.
- Older than `unit/contract`, seen in the simulator: on the pager, leaving an app by holding the encoder or Enter opens it again when the key is lifted. `ui_kit/pressed.cpp` lets go only of pointers and buttons, and
  `ui_kit/key_holder.cpp` hands over a key that is still held. Way out: stop held keys in `ui_set_default_group()`.
- `unit/m5-display-test`, read in the code: on the pager and the T-Deck, BOOT that takes the clock page away and is held for more than about 600 ms
  reaches the app below as a long press, as the half second after a cover is over by then. The repair: the shell drops a long press that began under a
  cover. For the first app with buttons that is used on such a board.
- Simulator only: it aborts when it is quit while an app that owns a timer is open (Stopwatch, Display Test).
- "Power off", "Sleep" and "Restart" during a recording, an upload or an update lost it: since `unit/m5-power` the watch asks first. Not asked: "reboot" and a new firmware from the desktop, the capture of WiFi Sniffer, the
  five seconds of Recorder on the watch, `restart` in the terminal, and a download by the browser.
- `unit/m5-power`, measured in the simulator by its reviewer, older: Settings saves brightness and the like only when it is left with its back button (`ui_sys.cpp`, `hw_set_user_setting()`), so a change is lost when the
  watch is switched off, restarted or put to sleep from the power menu while Settings is open. For the rewrite of Settings.
- `unit/m5-power`, read only: work that begins after the last look, while the watch already ends, is cut off without a word. In the simulator that is a moment, on a real board 1 to 2 s (saving the steps, stopping the radios, the power chip).
- Read by the reviewer of `unit/m5-power`: the question about the Wi-Fi network of an NFC tag (`ui_nfc_question.cpp`) keeps the display lit until it is answered, however long. So it was on the watch; since `unit/m5-power` the clock page of the
  pager stays lit under it too. It is meant to (`tools/dark_lit_scenes.mjs`), as somebody holds the tag. A limit, like the minute of the question before the watch ends, would be a small change of its own.
- Older than `unit/m5-power`, measured by its reviewer: when a message is drawn on a small board, the round corners of its card take about 24 KB (S3) or 42 KB (pager), but only 16 KB is asked for (`ui_kit/message_view.h`). With 20 KB free LVGL 9.5.0 of the
  simulator stands still on the S3; 9.6.0 goes on, with requests that are refused. The cure is the one of `hold_fill_room()` in `ui_kit/hold_to_confirm.cpp`: ask for what the corners take. For a small unit of its own.
- Older than `unit/m5-power`, found by its reviewer, read only: a key of a real pager or T-Deck cannot hold a control. LVGL sees it pressed for one read only (`keypad_read()` in `src/display/LV_Helper_v9.cpp`), so what needs a hold
  needs the button of the encoder or a finger there. In the simulator a key does hold.
- `unit/low-battery`: a sleeping watch is not checked, so a battery that runs out in sleep gives no warning; the power chip cuts the power. A
  timer that wakes the watch for it would be the way, and costs battery.
- `unit/low-battery`, read only: the pager stops giving power out at its USB port before it switches off, and it stays stopped if the chip then
  refuses. Switching it on again at once would do nothing, as the chip refuses both while USB is in (`enableBoost()` of the driver). "OTG Output" in
  Settings switches it on again.
- "Still on" and "Ship mode unavailable" do not appear when a message is open already: `ui_msg_pop_up()` (`ui_msg.cpp`) shows one at a time and drops the next.
- Older than `unit/low-battery`, read only: a watch that vanishes while it sends a file leaves the transfer at "receiving", and no next file is taken until
  someone cancels it on the desktop (`link_handle_packet()` in `web_tools_hw2.cpp`).
- Older than `unit/low-battery`, read only: the T-Deck has no power chip that says whether USB is in; the firmware takes more than 4200 mV
  for USB (`T_DECK_USB_DETECT_MV` in `src/LilyGo_T_Deck.cpp`). A battery below 3300 mV on USB counts as one without it, so the low-battery
  warning can come there.
- **Alarms, limits that were accepted** (`services/clock/alarm_slot.h` has the reasons). With a clock that is wrong at the start or for a while,
  an alarm can ring or be told a second time, and a "Once" alarm once more the next day. One that rang late rings again when the clock is set
  back an hour soon after, as at the end of summer time. One stays silent only if a wrong saved minute and a jump of the clock, or a long
  inexact sleep, come together (1 of 5,000 random lives with all troubles at once), or if the watch restarts within 250 ms after
  Network Time put a clock right that was ahead. With a full flash one from before a restart is told, not rung.
- "Sync now" in Settings (`hw_sync_time_from_ntp()`) writes the clock before Network Time has answered, wrong by the time zone. Older; only
  when it is pressed before the first answer.
- Switched off by the desktop while a message is open, the watch is dark but does not sleep until it is touched (`watch_shell_poll()`). Older than
  `unit/dark-apps`. Let a dark display without an app go on to sleep, but look at USB Disk first.
- In "Arrange apps" the back swipe takes the finger while a row is dragged. The order is kept.
- **A swipe that starts on "Restart" or "Power off" can act as a hold** if the UI stands still for longer than the 0.8 s of the hold in the
  middle of it. Seen in the simulator, stopped for 1.2 s during a swipe of 45 px: "Restarting..." is there (116,700 pixels differ). A
  simulator with the code of 3549fc2 does the same, so it is older than `unit/low-battery`. It is the likely cause when
  `tools/hold_rows_test.mjs` fails now and then at "ready for a hold after a swipe" on a busy computer (seen once, without a picture; it
  keeps one now). On the watch a UI that stands still could restart it under a swiping finger. Gets a unit of its own.
- The desktop's picture of the watch shows a dark app as if it were lit, so the first click after each display timeout only lights it.
- Older than `unit/dark-apps`: leaving Settings saves the brightness that it read when it was opened, so one that the desktop set meanwhile
  is lost (`hw_set_user_setting()` in the back handler of `ui_sys.cpp`).
- Older than `unit/dark-apps`, read only: a fade of the display holds the lock of the board for up to 1.3 s, so the desktop's recorder may miss
  about a second of sound.
- **The watch counted no steps until `unit/sensor-signal`** (2026-12-29, the user walked and Steps showed 0). For a line in the log the step counter asked the BHI260AP for the size of its queue with `bhy2_get_fifo_ctrl()`. Bosch's
  function has room for 16 bytes, the answer has 20: the driver reads its header, gives up and leaves the answer in the chip, which then holds its signal line high for good. The boards listened to the rising edge only,
  so nothing was read any more; read in the code only: Sensor and the others that use the motion sensor were silent then too. Proven on the watch: without that call alone the line goes low after the first signal. Now the call is gone and `check_architecture.py` refuses such calls. Answers no longer
  raise the line: seen on the watch, one that is read comes in 2 ms and the line stays low; not known is whether that helps against an answer left in the chip. A line that stays high is read again after 20 ms, later every 500 ms, and told once in `/api/logs`. This also covers a light sleep with only the motion sensor on. Still to try: "Open checks".
- Older than `unit/sensor-signal`, found by its reviewer, read only: after a sleep the first transfer from the BHI260AP can hold only a part of its queue. `BoardSteps::read_queue()` gives the age of the steps only
  to that first part, so the steps of the rest count as of now, not as of when they were walked. The total is right, but after a
  long sleep that can be most of the steps, and those from before midnight can land on the next day. A possible repair: repeat `update()`, with a limit, while the line rises again.
- Older than `unit/sensor-signal`, found by its reviewer, read only: `devices_probe |= ...` runs in two tasks without a lock (the late start of a part has a task of its own), so one of two flags set at the same moment can get lost,
  and that part then counts as missing until the restart.
- Settings > Vibration, older than `unit/haptics`: switching it off still vibrates once, because the row's own tap (`ui_tools.cpp`, about line
  1814) comes before the value changes; and a switch that could not be saved is not shown (`ui_sys.cpp:1092`).
- While the desktop's Wi-Fi scan runs, the watch answers other requests only after about 6 s, once after 13 s. Seen on 2026-12-26, older
  than `unit/web-faults`.
- Older than `unit/web-faults`: new firmware counts as good before `setup()` runs (`esp32-hal-misc.c:225` of the Arduino core), so a build
  that crashes later is not rolled back and restarts until it is flashed over USB. The plan is
  [`next-step-ota-rollback.md`](next-step-ota-rollback.md).
- Older than `unit/web-faults`: no roll-back after the first update from the desktop that follows a flash over USB. `boot_app0.bin`, which USB
  writes, gives the slot the state "undefined", and `can_rollback` wants "valid". Same plan, its change 6.
- After `unit/hold-standstill`: a long press that LVGL or `Button2` measures still takes a standstill for holding. It opens the editor of the face, lifts a row of the app list, opens a profile in LoRa
  Hub, changes the pattern in Display Test, adds a step in the level pages, or opens the power menu with the side button. Nothing is switched off or deleted by it.
- Older than `unit/hold-standstill`: if an encoder loses the focus while its button is down, the fill of a held row stays until the next press.
- `hold_rows_test.mjs`, "a swipe during a standstill", can fail on an extremely busy Mac. It hides nothing: repeat it.
- Found by `unit/real-cards`, older: a dropdown that gets the focus stops its page from scrolling although nobody touched it, for example after the row before it was deleted. LVGL takes memory without
  asking when the focus moves. On a 410 px wide display the BLE list cuts an address to "c8:2b:9...". Thermal and Mic may hit an assert when they are closed without their back handler: not confirmed.
- Older than `unit/real-cards`: a text in a row is cut after 24 bytes, so it can end in half an accented letter (`ui_kit/value_row.cpp`).
- Older than `unit/real-cards`: choosing a row of the picker page after its dropdown was deleted below it restarts the watch (`ui_kit/picker_page.cpp:31`). Seen with a test script; no app is known to do it. Fix: ask
  `ui_exists(dropdown)` first and only slide the page out.
- Pager, found by `unit/real-cards`: Backspace under the low battery page goes back in the app below it. In plain text fields of LVGL the Escape that Backspace becomes is taken as an invisible character.
- S3, older: a slow back swipe on a page that does not scroll ends at LVGL's long press (400 ms), not after the 1,000 ms meant for it.
- Older than `unit/real-cards`: scrolling does not bring a hidden title bar back, although the code means it to; LVGL sends the scroll event without the finger. A touch at the top edge or a key does.
- Found by `unit/wiring`: `wiring/low_battery_wiring.cpp` still decides things (what counts as "meanwhile", when to warn or switch off), without a unit test. For a small unit of its own: the decisions into `services/power/`.
- Older than `unit/wiring`: if the very first app after the start throws, the launcher wipes in over itself.
- Found by the reviews of milestone 5, older: `ui_kit/card.cpp:17` and the label in `ui_kit/pills.cpp:29` use a widget without asking whether it was made. If exactly that one is refused, the program crashes. It takes another
  task that uses up the memory after the shell has asked for its room. Every app with a card; for a small unit of its own. The colour of a pressed round button or pill stays that of the old accent when the theme changes
  while the app is open (`ui_kit/round_button.cpp:29`, `ui_kit/pills.cpp:22`).
- Repaired by `unit/card-lock`, only read, not seen on a watch: an unmount hit a read of the music player or of USB Disk. Unmounting and mounting take the lock of the SPI bus now, waiting 100 ms at most and a second around a sleep. If
  the lock does not come, a mounted card stays mounted: the loop tries again, the desktop says "busy", and light sleep leaves the card its power. A card that could not be mounted for that reason does not count as failed.
  **For the watch:** pull the card out during a song; light sleep and deep sleep during a song; open Music during a song from the card, and after the card was out and in again.
- Repaired by `unit/web-card-lock`, only read, not seen on a watch: an unmount could hit the server's task inside a file. Terminal, Scripts, Automation, TOTP, Wardrive and the log of Evil Portal used the card with no lock at all, and four
  functions of `web_core.cpp`, `web_desktop.cpp` and `web_fs.cpp` closed a file without one. Each access has the board lock now, most of them through `services/locked_files/`, and `tools/web_card_lock_test.py` looks for a new one without it: it knows the
  usual ways, follows calls within a file only, and says at its top what it does not see. A script, rule, account or CSV that did not fit on the card is now an error (`write_failed`); before, the answer was "ok".
  These files are now written beside the old one and swapped in, as in `hw_config.cpp`, so a full card or a stop of the watch leaves the old or the new one whole; a `.tmp` of 0 bytes, which a stop during the writing leaves on FAT, counts as not there.
  Accounts and rules that could not be read, or not all of them, are never saved again from what was read: before, one failed read while an account was added or deleted lost all others. A script longer than 16 KB is refused; before,
  its first 16 KB ran.
- Found by `unit/web-card-lock`, older, only read: these send their answer with a mutex held, so a slow browser can hold up whoever wants that mutex, as it was in Wardrive: `handle_pair` (`web_core.cpp`), and routes of Deauth Flood,
  LoRa, NFC, Presence, Recorder and Sentinel; the list is `SENDS_WITH_A_MUTEX` in `tools/web_card_lock_test.py`. For a unit of its own.
- Found by `unit/web-card-lock`, not repaired: a file that the Files app writes at the same moment as its own tool uses the same `.tmp`. The desktop cannot delete a script that it cannot open, such as one longer than 16 KB: Files can.
- Found by the last review of `unit/web-card-lock`, small: two accounts of the Authenticator with the same issuer and name cannot be told apart, so if the list changed in between, the wrong one of the two can be deleted. A name that is not
  UTF-8, from a file made by hand, always gets "The accounts have changed" in the browser; the watch can delete it.
- Found by `unit/card-lock` and its review, older, only read:
  - BadUSB and NES read the card without any lock, so an unmount can still hit them inside a read. No build of ours has the USB keyboard of BadUSB, and none was found to have the emulator (nofrendo). BadUSB needs the lock of
    the SPI bus around each line; NES cannot have it, as on the pager the display needs the same lock.
  - A paused song keeps its file open. After an unmount and a new mount, light sleep is enough, its file number can belong to another file: the song then reads that one, and closes it when it ends. The same holds for every
    file of the web server that is open between two of its blocks: an upload, a download, a page of the desktop, the ZIP of the desktop, a recording, a capture of the sniffer and a file from another watch.
  - USB Disk: if the card is changed for another one, of whatever size, the computer can write blocks of the old one, which it kept, to the new one. `USB_MSC.cpp` takes the size once, when USB Disk starts, and never compares it.
  - `sdcard_uninit()` of the Arduino library uses `card->spi` once more after it has freed the card (`sd_diskio.cpp:724`), in every unmount.
  - Music stays open, the web server is off, and the card is taken out and put in again: songs fail until Music is opened again.
  - `isCardReady()` of the board library says no when the bus is busy for 100 ms: the player then skips a song, and USB Disk says that there is no card.
  - When a card could not be mounted only because the bus was busy, the pages do not say so: SD Card says "Mount failed" or "Not mounted", the old file page "No SD card detected", and the desktop `sd_missing`. Trying again helps.
  - Mounting from the service first tries the lock of the bus and gives it back, then the board library takes it (`BoardSlot::mount_at()`). If another task takes it between the two and keeps it for over 100 ms, the card still counts
    as failed until it is taken out or somebody mounts it.
  - Music and the radio list wait for a busy bus for a second at most, and are then without the songs and stations of the card; only the log says why. A LoRaWAN join keeps the bus for longer.
  - Deep sleep could hang during a song from the card, as `hw_sleep()` deleted the player's task inside a transfer. It ends the song first now, but only for 300 ms: a player that hangs in a read of a bad card for longer is still
    deleted there.
- Found by the reviews of `unit/m5-sd-card`, older: light sleep and the lists of music and radio, if the card is not mounted, mount it past `services/storage/`; an unmount from the desktop does not survive light sleep; a mount from the desktop tries all speeds in one go
  (about 2.4 s with a dead card, a guess until a watch has measured it); the web server and Files ask for the free space on the UI thread, up to about 10 s once per mount when the card has no
  valid stored count.
- Found by the reviews of `unit/m5-sd-card`, step 2, only read, not seen on a watch:
  - If one card is taken out and another put in before anybody looked at the slot, the mount of the first one stays. The desktop looks once a second and SD Card twice, so it takes a time when neither is on. Once a look saw the
    empty slot, the loop looks again half a second later and unmounts (`CardStorage::poll()`). In SD Card the results of the old card stay as well if the new one has the same size.
  - If only `usedBytes()` fails after a good total, the whole card counts as free until the next reading (`services/storage/esp/card_slot_esp.cpp`, `space()`).
  - A fault of the I2C bus that lasts longer than 700 ms can still unmount a card that is in use: the pin then says twice, half a second apart, that the slot is empty.
  - Where the pin that sees the card is broken, SD Card says "No card" and offers no way to mount.
- Older than `unit/m5-alarm`, in `services/clock/`: a snooze of a second alarm replaces the first one, and the toast does not say so; a restart during a snooze loses it, and a "Once" alarm is off by then. Both are in `clock.h`.
- When the watch does not know the time, a new alarm shows "On" without saying when it rings (`unit/m5-alarm`, as before).
- Found by the review of `unit/alarm-says-when`, both older:
  - A clock that is not set still gives a time: with the RTC at 2000-01-01 00:05, an alarm of Monday 7:00 says "Rings in 2 days 6 h", now also after a change of its days. Cure: `is_known()` in `SavedAlarms::rings_in_s()` (`services/clock/saved_alarms.cpp:153`).
  - The same days tapped again after "The change was not saved" are written again, and if that succeeds nothing says so.
- Older than `unit/alarm-says-when`, only read: an alarm that is switched off within 1.4 s after "Rings in ..." leaves that message until its time is over; and `ui_toast()` without memory for a new message leaves the old one (`ui_kit/toast.cpp`).
- Older than `unit/real-cards`, only read: an endless roller that a key turns on a scrolling page takes the value that was not confirmed (`shell/tests/lvgl/closing_busy_widgets_test.cpp:65`). If LVGL refuses the timer of
  the title bar's clock, deleting the page goes wrong (`ui_kit/title_bar.cpp:111`).
- Older than `unit/wiring`, only in the simulator: quitting it with the sample app open usually aborts (8 or 9 times in 10). Likely `web_tool_sample_app_dev.cpp:73`, which closes an app on a host that is being destroyed.
- `reboot` in the Terminal of the watch itself (older than `unit/step-counter`, only read): `web_ui_run()` is called on the UI thread, so the screen stands still for 3 s; and if the
  web desktop was not started since the start, nothing runs the job, and the watch restarts only when somebody switches the desktop on (`ui_terminal.cpp:54`, `web_tool_term.cpp:207`,
  `web_core.cpp:1285`). Fix: no wait for this job, and create `s_ui_timer` in `web_server_init()`. For a small unit of its own.
- An app that the desktop opens while the display is dark is not told that it is dark, so it draws until the light comes. Every app; only read in the code.
- BLE Scanner, older than `unit/ble-flaws`: a short name in a later advertisement replaces the full one until the answer comes
  (`domain/found_device.cpp`); keep whether the name is the full one. The desktop page can stay on "Scanning…" when the event of the
  end is left out for lack of memory (`web/apps/scanners/app.js:100`). Names only in Cyrillic, Greek or Chinese letters, or
  only emoji, count as unnamed, so "Named only" hides them: a question for the user.
- `hw_config.cpp:79` leaves the file open when the memory runs out while it reads. A damaged file on the flash wins over a good copy on the
  card. For every file in `config/`.
- `httpd_stop()` ignores that its message was refused and then waits for ever. That needs all memory to be used up at that moment.
- Structure check: `ui/`, the shell and services may include headers from `tests/` folders; `apps/<id>/description/` or `list/` would get the
  rules of `app_description` and `app_list`. Services that include inner headers of other services are refused now; the 14
  places from before and two new ones (`background_task.cpp` and `haptic_motor_esp.cpp` with `board_lock.h`, as 3 of the others)
  are in the exceptions.
- On the watch, every wait for a `std::condition_variable` takes about 100 bytes of internal RAM for as long as it lasts, and
  the library does not look whether it got them: without any the watch restarts. Read in the library's machine code only.
- `ui_sensor_logger.cpp` is used by nobody (listed as dead code in `contract-review.md`). On the T-Watch S3 `seq` of the motion data grows by 2 to 3
  for each read of the desktop.
- `create_msgbox()` of the old apps has no test of its own. A message that a reset handler opens through `ui_msg_pop_up()` could no longer be
  closed (`ui_msg.cpp:39`, read only); no handler does that.
- `ui_kit/made.h` says that LVGL returns nullptr without memory; on the watch it restarts.
- With an encoder: rows made on a page below while a `SubPage` is open are reached, and can be tapped, although nobody sees them,
  until the page closes; after that they are reached like the others. LVGL puts every new widget into the default group. No app
  of today does this on the pager. Plan for the first one that needs it, about 6 lines: `ui_try_build()` makes the group in
  which the page of its parent waits the default one while it builds; it is the group of that page's back button. Then the
  rows wait with the rest. For that the app has to build them with `ui_try_build()`, as Stopwatch does on the Ultra.
- The API test, run twice against one mock, fails two checks the second time (Terminal log, alarm of Faro). A fresh mock passes.
- A network stream request that is dropped from the play queue leaks its two strings, a few dozen bytes each time (`hal_interface.cpp`,
  `drop_queued` of `worker_state`). Older than `unit/exclusive-mode`.
- A target scan of Deauth Flood for the desktop holds the Wi-Fi radio, so an app that pauses Wi-Fi or the web desktop is refused
  ("Stop Deauth Flood first.") for the few seconds it takes, although it also pauses scans. No app does that today.
- `build_host_program.py` ends at once on SIGTERM and leaves its compilers running for a moment. On Ctrl-C it waits for them.

- With no PSRAM left at all, a touch already restarts the watch: LVGL starts a timer for it (`ui_kit/back_swipe.cpp`) and is
  refused. The reserve only helps once an app is closing, for whatever reason. Seen by the reviewer in a test. Older than
  this work, and it takes all of 8 MB being used up; the check before an app opens makes that less likely.
- `lv_obj_is_valid()` read deleted widgets with LVGL 9.6. Solved: `ui_exists()` takes its place everywhere, and the structure
  check refuses the old name.
- `/api/input` answers 400 where it should say busy (503), when the UI thread does not answer within 3 s
  (`handle_input()` in `web_screen.cpp`). Older than this work.
- **Random input (`storm.mjs`), explained on 2026-12-26.** Scripts to repeat all of it: `review-tests/random-input/`. Three units of
  their own, none started:
  1. **Queue of `/api/input`**, on the watch too, in `dev` too: gestures are queued without a limit (`s_steps` in `web_screen.cpp`),
     so a script that sends faster than they are played keeps the watch busy for minutes, and an app seems not to close. Terminal has
     no fault. Fix: 503 while more than about 2 s of gestures wait, and 503 instead of 400 when the UI thread does not answer; the
     queue as a small class with a host test; `storm.mjs` waits until its gestures are played.
  2. **Memory of LVGL in the simulator: solved by `unit/sim-memory`.** LVGL had a pool of its own of 576 KB there, so an app that failed
     to open for want of memory could crash or hang it. Now it takes its memory from the simulated PSRAM, as on the watch, and the
     reserve for closing prevents that (499 rounds without a fault; without the reserve it crashes again). "Free" and "largest" are
     two figures, and a failed check of LVGL is logged and ends the program. `tools/lvgl_memory_test.mjs` repeats it.
  3. **LVGL 9.6.0 in the simulator**, as on the watch. 9.5.0 retries for ever in `draw_buf_flush` when a picture layer does not fit:
     scroll the app list, then open Music Eyes. Screenshots may change.
- Mic: when the microphone does not start, its error screen has no way back. Always so in the simulator. To fix
  in the rewrite of Mic.
- Hold bug: a back swipe that is too short and starts on "Restart" in Power still fires the hold and restarts the watch.
  Seen in the simulator from before the work, so `dev` has it too. LVGL reports the cancelled touch
  (`LV_EVENT_INDEV_RESET`), but the hold code does not listen for it. Very likely the cause of the restart at 18:24.
- LoRa Hub: "Send" sends as soon as it is touched (`ui_lora_hub.cpp`, about line 2125), so a back swipe that starts on it
  should send the message too. Read in the code, not tried. To fix in the rewrite of LoRa Hub.
- Walkie keeps sending while the page scrolls under the finger, until it is lifted: LVGL reports no end of the press then.
  To fix in the rewrite of Walkie.
- Press-and-hold rows, older than `unit/hold`: with an encoder, in the simulator only, the fill stays when the focus moves away. For a small
  unit of its own.
- A notification from the web or a rule that arrives while a message is open is listed and answered with "ok", but never
  shown (`ui_msg.cpp`). For a small unit of its own.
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
- Some answers of the web server say "ok" although nothing happened, older than `unit/exclusive-mode`: `web_ui_call()`
  gives up when the UI task is busy for 3 to 10 s, and its `false` is ignored. `handle_sd_mount()` in `web_core.cpp`
  then answers "ok" and publishes a card that was not mounted; 38 calls in the web files ignore
  it, not checked which of them give a wrong answer. Read in the code only. For a small unit of its own.
- `tools/web_api_test.mjs` does not say that its simulator needs a fresh card from `tools/make_test_card.sh`; started
  without one it fails in places that have nothing to do with the change under test.
- Test tools, older than `unit/test-tools`, for a small unit of its own: a test in a folder that no
  script searches (`services/memory/tests/deep/`) or with another kind of name is silently not run.
- Structure check: a `.cc` file in `core/` is not looked at, and an `#include` of a macro is not seen. (Includes in angle brackets are
  looked up since then.)
- Older than `unit/owners`: the volume in `web_tool_audio.cpp` is written without the lock and read by the server's task (harmless on
  the watch, `std::atomic<int>` solves it); stopping a recording before its first sample answers 500. Simulator only: its server
  detaches request threads, so a recording started while the server stops goes on.
- LVGL needs memory while it deletes a page (14 to 15 requests with 9.6). If there is still none then, the watch restarts.
- Web server, older than `unit/lock-break`, read in the code: a sleeping browser can hold the server for 20 to 30 s,
  because lwIP reports a partly sent event as sent; `web_transport_ws_close()` can lose its
  message when the queue is full, and the old tab keeps one of 4 connections; `handle_pair` answers while it holds `s_lock`.
- BLE Scanner: `start()` waits on the UI thread with the board lock held, up to about 13 s when the Bluetooth chip is stuck (the old
  app up to about 10 s); milliseconds otherwise. Read in the code. NimBLE's `NimBLEScan::stop()` can race its own task.
- `web_boot_probe.mjs` starts Chrome with a copy of its own of what `headless_chrome.mjs` does, without its time limits: a browser
  that does not answer holds it up for ever. Small unit.
- `ui_signal_row.cpp`: on small screens the name uses the row's font, other rows the caption font. When an S3 or pager app shows it first.

- Wi-Fi, older than `unit/wifi`, read in the code: the watch's own access point also opens 20 s after a Wi-Fi tool took
  the station off, over the running tool (`web_core.cpp`, only phone setup is excepted; with Evil Portal it would replace
  the portal's). And if the first join since the start is cut off by "Forget network" or Wi-Fi off, the core may join
  again by itself. To fix with the Wi-Fi tools.
- Alarms: a time zone that a person picks and "Sync now" in Settings count as Network Time, as both change the clock through it. So an
  alarm the clock jumps over then still rings up to 10 minutes late, which a clock set by hand does not cause.
- Ring page: a back swipe that starts on the Snooze button closes the page and seems to snooze. It was so before `unit/clock`.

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
