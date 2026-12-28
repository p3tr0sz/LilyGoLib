# Stopwatch, Timer, Alarm, Compass, Vibration: what they share

Read on 2026-12-26, `feat/app-platform` 9d3868c. Nothing was built, run or tried on the watch: "read in the code" is meant for every fault here.
Paths are below `examples/factory/`. `WC` = `ui_watch_clock.cpp` (1,279 lines, 16.6 KB code, 636 bytes static, in every watch build).
One file per app beside this one: `stopwatch.md`, `timer.md`, `alarm.md`, `compass.md`, `vibration.md`.

## 1. What is shared today

| What | Where | Used by |
|---|---|---|
| Engine: LVGL timer, 250 ms, from the start of the shell for ever | WC:488-526, started in `ui_watch_shell.cpp:559` and at each opening (WC:1258) | Timer, Alarm |
| Ring page over everything | WC:71-77, :366-482 | Timer, Alarm |
| Wake-up time for light sleep | WC:347-364, used in `ui_watch_shell.cpp:354` | Timer, Alarm |
| Digits in cells that do not jitter | WC:82-148 | Stopwatch, Timer |
| Round buttons, tinted icons, plain boxes | WC:530-600, :739 | Stopwatch, Timer |
| Wheels for hours and minutes | WC:185-189, :846, `ui_watch_pages.cpp:1091-1139` | Timer, Alarm (and Date & time in `ui_clock_tools.cpp`) |
| Page pointer `clock_app_page`, opening, closing | WC:1241-1277 | all three |
| Vibration kinds | `hal_interface.cpp:4868-4912` | all but Compass |

Compass shares nothing with the others. Vibration shares only the haptics.

## 2. The engine, exactly

This is the old program. Since 2026-12-26 `services/clock/` and `shell/ring_page.*` do this work (section 3), the pages are in
`ui_watch_stopwatch.cpp`, `ui_watch_timer.cpp`, `ui_watch_alarm.cpp` and `ui_watch_clock_parts.*`, and `ui_watch_clock.cpp` is gone:
line numbers with `WC` are those of commit 0cacce3.

1. Each 250 ms: end of the timer, then due snooze, then the clock. Each opens a ring page; a later one closes the earlier (WC:425).
2. The clock is read over I2C from the RTC every time, four times a second, all the time (`hw_get_date_time`, `hal_interface.cpp:2735`).
3. When the minute differs from the last one seen, the first alarm that fits rings (`break`, WC:518). "Once" is switched off and saved first.
   The first look after a start only remembers the minute.
4. Stopwatch, timer and snooze count in `lv_tick`, which is `millis()`. The alarm counts in clock time.
5. Before light sleep the shell asks for the milliseconds to the nearest of timer, snooze and alarm (+ 500 ms); 0 means none. After waking the engine runs with the next LVGL round.
6. Waking a dark display goes through `watch_shell_wake()` (`ui_watch_shell.cpp:380-398`), also with the display off inside an app or on the lock clock.

## 3. As services

**`services/clock/`** is built. Its header `clock.h` is the only one others include: `clock_service()` gives four objects, on the UI thread only.
- `stopwatch` (`LapStopwatch`): start, pause, reset, lap, elapsed, laps as time since the start. `lap()` answers Added, Full or NotRunning. 64 bits, so 49.7 days are no limit.
- `countdown` (`Countdown`): start in seconds, pause, resume, cancel, state, left, length; the recent lengths, read and remembered. The app decides that a preset is not remembered.
- `alarms` (`Alarms`): 4 slots, read, write, remove, `rings_in_s(slot)`; the running snooze and its cancelling. The rule "when does it ring next" is once, in `alarm_rule.*`.
- `ringing` (`Ringing`): for the shell only.
- `write()`, `remove()` and `remember_length()` say when nothing was saved. The old pages do not tell the person yet; the new ones can.
- The RTC is read once a minute, only while an alarm is on, and after sleep or when somebody set the clock. So an alarm rings up to about a second after its minute began. A time that does not fit the time gone by counts only when a second reading agrees, 250 ms later: the driver does not say when a reading failed.
- The clock set back: a minute that comes again rings again, except within two minutes (of the clock that never goes back) after the ring began, as after a small correction by the network.
- Interfaces for the milliseconds, the RTC and the store; `hal/clock_hal.cpp` has them on `milliseconds_since_start()` (`core/time/clock.h`), `hw_get_date_time()` and settings.json, whose form did not change.
- Tests: `services/clock/tests/`, on a watch whose time the test moves (`fake_clock_parts.h`). An app's own tests write a fake of the interface it uses.

**The ring page is `shell/ring_page.*`**, connected in `wiring/ring_wiring.cpp`. It lies on LVGL's top layer over every app, asks the service each 250 ms, wakes the
display, and vibrates each 1.2 s. A ring nobody answered in 60 s leaves the notice "Missed alarm" or "Missed timer".

**`services/haptics/`**: `play(kind)`, the chosen tap effect, on or off, muted. `hw_feedback()` and `hw_haptic()` stay as calls into it. Users: these apps, the ring page, hold-to-confirm, `/api/notify`, Settings.

An open Timer page learns that the timer ended from its own refresh (200 ms), which reads the state from the service.

## 4. What `ui_kit` and the contract lack

| Part | Today | Needed by |
|---|---|---|
| Wheel, wheel page, number options | `ui_watch_pages.cpp:1091-1139` | Timer, Alarm, Date & time |
| Action pill, icon pill | :317, :1194 | all but Compass |
| Toast | :1402 | Alarm, Timer |
| Hold to confirm with the usual vibration and hint | :1429-1442 | Alarm |
| Level row (behind `ui_create_card_slider`) | :1355 | Vibration |
| Tappable info row "Time  07:30 >" | WC:1076, also `ui_clock_tools.cpp:435` | Alarm, Date & time |
| Round button, tinted icon, digit cells | WC | Stopwatch, Timer, ring page (digits not) |
| Secondary text colour, caption font | `unit/ble-scanner` brings them to `theme.h` | all |
| Page margin, danger colour 0xE5484D, fonts 48 and 100 px | `ui_define.h`, WC:42 | Stopwatch, Timer, Alarm, ring page |
| Message box | `ui_tools.cpp:766` | Compass |

**A sub-page that tells its owner it is gone.** Today `LV_EVENT_DELETE` sets the pointers to null; apps may not use it. `ui_push_page` has no notice when a page is
left by a swipe. Alarm needs it most (three sub-pages, and the list below is refreshed). `ui_exists()` is no full answer, an address can be used again. One solution in `ui_kit` for all apps, before Alarm.

## 5. Order and what can run at the same time

1. **First, one unit, by one agent** (B3 in [`contract-review.md`](contract-review.md), section 7): `services/haptics`, `services/clock`, ring page in the shell.
   `services/haptics` is merged first, on its own: Vibration waits only for that part. `hw_feedback()` and `hw_haptic()` then call the service. `ui_watch_clock.cpp` is cut into one file per page, on the new service, so the next agents share none. Behaviour
   stays, tests come with the service. The `ui_kit` parts above and the notice for sub-pages are a unit beside it (B2).
2. **Before it:** the missing screenshots with the old program (`baseline/program`), see point 8 of each file. Ring pages too.
3. **Then at the same time:** Stopwatch, Timer, Alarm, Vibration. Each writes `apps/<id>/`, deletes its old file, and changes its own lines in the shared files below.
4. **Compass** needs nothing from step 1 but the message box, and touches `ui_compass.cpp` and `sensor_apps.cpp` only. See question 8 first.

Vibration can start before the clock service is done, as soon as B1, B2 and `services/haptics` are merged. Its agent does not build that service.

Files that several of them touch, each only its own lines ("Work by subagents" in [the plan](../../next-step-sd-apps-and-memory.md)); the coordinator solves the conflicts at the merge:
- `shell/old_apps/clock_apps.cpp` (Stopwatch, Timer, Alarm, Clock Tools), `hardware_test_apps.cpp` (Vibration), `sensor_apps.cpp` (Compass)
- `shell/tests/app_table.h`, `tools/architecture_exceptions.txt` (`ui_watch_clock.cpp`, `ui_compass.cpp`), and the declarations in `ui_define.h`

`apps/app_list.cpp` needs no change, the names of the entries stay.
**Clock Tools** (`ui_clock_tools.cpp`, 550 lines) is not one of the five: on the watch it is only Settings > Date & time, on other boards an app. It uses the same wheels, so it gains from step 1, and goes with Settings.

## 6. Faults of today that concern more than one app

Alarm and engine (1 to 4 and 7 are gone with `services/clock/`, and so is the load; 5 is as before, but not within two minutes after the ring began; of 6 the service can show and cancel the snooze):
1. **An alarm can be missed.** Only a look within its minute rings it. Missed when the watch wakes later: the sleep timer runs on the chip's internal RC clock
   (sdkconfig `CONFIG_ESP32S3_RTC_CLK_SRC_INT_RC`), and one minute in 8 hours is 0.2 %. Also when Network Time, the desktop (`/api/time`) or Settings moves the clock
   over the minute. How far the clock drifts: not measured; `docs/watch-ui-roadmap.md:188` lists the check on hardware as open.
2. **The day is not in the comparison.** The minute is meant to be "minute of the year" (WC:503), but `tm_yday` is never filled in by the RTC library (SensorLib `RTC_DateTime::toUnixTime()`).
   In the present build it is always 0. So if the watch sleeps from an alarm's minute to the same minute of the next day without a look in between, that one does not ring.
   The value is officially undefined: another compiler or library version could make it random, and alarms ring again and again or never. The service should compare year, month and day itself.
3. Two alarms in one minute: only the first rings; a "Once" in second place stays on for the next day.
4. Timer, snooze and alarm due together: only the last ring page is seen.
5. Clock set back: an alarm that has rung rings again when its minute comes again, against the comment WC:505.
6. A single snooze for the watch, invisible, not to be cancelled, also after its alarm is deleted; lost at a restart.
7. After 60 s the ring ends without a trace. A person who did not feel it never learns of it.

Load: the engine reads the RTC four times a second for ever, although once a minute would do. The pages' timers (50 and 200 ms) go on with a dark display inside the app.

Settings: each change of an alarm, recent length or tap effect writes the whole `settings.json` twice (flash, card) on the UI thread; failures are not shown.

**Outside this group, found on the way:** the daily reset of the step counter compares `tm_yday` too (`hal_interface.cpp:4710`, :4730). As it is always 0 on the watch, the steps
probably never start again at midnight. Not seen on the watch. Deserves its own unit.

## 7. Questions for the user

Until answered, the rewrite keeps today's behaviour.
1. An alarm whose minute was passed asleep or by setting the clock: ring late? Up to how many minutes? Recommended: yes, up to 10 minutes, except when a person sets the clock by hand.
2. Two alarms at the same minute, or alarm and timer together: one ring page after the other? Recommended: yes for timer and alarm; two alarms of the same minute ring once, and both "Once" go off.
3. Snooze: should the Alarm page show it and let one cancel it? Should deleting or switching off the alarm cancel it? Recommended: both.
4. A ring that nobody stopped in 60 s: leave a notice ("Alarm 07:30 missed")? Or ring longer? Recommended: a notice.
5. Stopwatch: Reset clears without asking, and nothing on the watch face says that a stopwatch or timer runs. Keep both?
6. Stopwatch, timer and snooze are lost at a restart and may run a little wrong while the watch sleeps (the time then comes from the RC clock). Take the RTC as reference, and
   save a running timer? Recommended: the RTC as reference, once the drift is measured on the watch.
7. Vibration: "Play" does nothing when Settings > Vibration is off. Say so with a toast, or play anyway? Recommended: play anyway, the person asked for it.
8. Compass: no board here has its sensor and no build contains it. Leave it on the adapter with the other boards' apps (the plan has it in group 2)? Recommended: yes.
9. Small faults of display (switch still off after picking a time, "Once" still shown as on after ringing): correct them in the rewrite? Recommended: yes, each with a test.
10. Steps not starting again at midnight, and the undefined day of the year: a small unit of its own now, before the rewrite? Recommended: yes, check on the watch first.
