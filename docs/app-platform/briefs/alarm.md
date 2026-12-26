# Inventory: Alarm (`alarm`)

Read on 2026-12-26, `feat/app-platform` 9d3868c. Paths are below `examples/factory/`. Read `group-clock.md` first: engine, ring page and
wake-up are described there. `WC` = `ui_watch_clock.cpp` as it was in commit 0cacce3. Now the pages are `ui_watch_alarm.cpp`, on `services/clock/`;
what they share with the other two apps on the screen is in `ui_watch_clock_parts.*`.

## 1. Files

| What | Where |
|---|---|
| When the next one rings, "Rings in" | WC:299-345 |
| Ringing and snooze | WC:63-79, :366-482, :496-520 |
| Names of repeats | WC:214-244 |
| Pages | WC:175-183 (pointers), :933-1239, `repeat_ui` :1020-1023 |
| Saved alarms | `hal_interface.cpp:2541-2572`, settings struct :56, JSON :597-606 and :665-673; `hal_interface.h:1398-1410` |
| Wheels, pills, toast, hold | `ui_watch_pages.cpp:1091-1139`, :1194, :1402, :1429 |
| Description | `shell/old_apps/clock_apps.cpp:40-49`, `shell/tests/app_table.h:95` |

## 2. What a person notices

- Only with the watch UI, like Stopwatch. Icon is the old clock, `img_clock`. Opened from the list, and from the watch face: the default
  bottom-left corner and every corner that shows the date (`ui_watch_face.cpp:48`, :102). Corners saved as "Clock Tools" open it too
  (`core/app/app_past_names.cpp:35`).
- **List** ("Alarm"): one pill of 96 px for each alarm in the order of the slots, not of the time (WC:1202-1222): "07:30" in large digits, the
  repeat in grey, "On" in the accent colour or "Off" in grey; the time is grey when off. Without alarms "No alarms". Under them a pill
  with a plus, hidden when all 4 slots are used (WC:1220); nothing says that 4 is the limit.
- **New alarm** (plus): sub-page with wheels for hour and minute, endless, starting at the time now, and a pill with a check mark.
  It saves an alarm that is on and rings once, and says "Rings in 8 h 12 min" or "Rings in 5 min", rounded up (WC:333-345).
- A tap on an alarm opens **"Alarm"**: switch "Alarm", rows "Time  07:30 >" and "Repeat  Weekdays >", and a red pill with a bin.
  - Switch: saves at once; on also says "Rings in ...".
  - Time: sub-page "Alarm time", the same wheels. Confirming turns the alarm on, also if it was off (WC:965).
  - Repeat: sub-page "Repeat". Card with "Once", "Every day", "Weekdays", "Weekends", a check mark at the one that applies; card
    "Days" with a switch for each day, Monday first. Each tap saves at once, no message (WC:1044-1068).
  - Bin: hold for about a second; a tap says "Hold to confirm". Then "Alarm deleted" and back to the list. The slot is free again.
- Names (WC:226-244): a preset by its name; up to three days "Mon Wed Fri", more "Mo Tu We Th Sa". Too long ends in dots.
- **Ringing** (WC:423-482): the display turns on, a black page over everything: bell, "Alarm", the time in large digits, "Snooze 9 min" (grey) and
  "Stop" (accent). ALERT vibration at once and every 1.2 s, no sound. Taps do not reach what is below. After 60 s it goes away by itself, without a trace and without a snooze.
  "Once" is switched off when it starts to ring (WC:513-516).
- **Snooze:** toast "Snoozed for 9 min", rings again after 9 minutes with the original time, any number of times. One snooze for the
  whole watch. It shows nowhere and cannot be cancelled; also not by switching off or deleting its alarm. A restart loses it.
- **Goes on after closing**, and in light sleep: the watch wakes half a second after the minute begins (WC:33, :358-362). Not from deep
  sleep or power off. After a start, an alarm for the minute in which the watch starts does not ring (WC:506-508).
- Setting the clock forward onto the minute of an alarm rings it; jumping over the minute skips it. The clock can also be set by the desktop when it
  connects (`POST /api/time`, `web_core.cpp:565`), Network Time and Settings > Date & time.
- Vibration rings also with Settings > Vibration off.
- **Saved:** 4 alarms in `settings.json`, `alarms: [{flags, hour, minute, days}]`; flags 1 used, 2 on; days bit 0 = Sunday, 0 = once.
  On internal flash and the card. A failed write is not shown (`hw_set_watch_alarm()` returns nothing).

## 3. What it holds

- Static, always: `alarm_ui` 32, `repeat_ui` 44, `snooze` 12, `ring` 20 bytes, wheel options 252 bytes shared with Timer; saved 16 bytes.
- While open no timer of its own: the list is built again after a change made here. The engine timer (250 ms) runs always.
- No buffers, tasks, files or radios. Every change writes `settings.json` on the UI thread.

## 4. Web and others

- No route or event for alarms; `presence.alarm` is another thing. `POST /api/time` moves the clock under them.
- Shell: `ui_watch_shell.cpp:354` (wake-up), :559 (start of the engine). `watch_shell_wake()` is called by the ring page (WC:427).
- `hold_to_confirm` protects the bin.

## 5. Description under the contract

`"alarm", "Alarm", "Set alarms that wake the watch at a chosen time.", AppCategory::Clock, &img_clock`, `TitledPage`, availability as
Stopwatch, no resources, no buffers, needed memory 0. `img_clock` is shared with Clock Tools.

## 6. Proposed split

| Part | Content |
|---|---|
| Service, built | `clock_service().alarms` of `services/clock/clock.h`: read, write and remove by slot, `rings_in_s(slot)`, `snoozed()` (slot, time of its alarm, time left) and `cancel_snooze()`. Ringing and the wake-up are the shell's |
| `domain/` | `repeat_words` (names, order of days), `rings_in` (text), row text |
| `application/` | `AlarmEditing`: list, add, switch, time, repeat, delete, on the service's header; answers with what to say |
| `infrastructure/` | None |
| `ui/` | `list_screen`, `alarm_page`, `repeat_page`, `time_page` |
| `web/` | None today |

- Four slots, their order and the index are part of the saved form: keep them. The app should name an alarm by its slot.
- Changing, switching off or deleting an alarm does not end its snooze, as before. If the page is to do so, it compares the slot and calls `cancel_snooze()`.
- `write()` and `remove()` are false when nothing was saved: the alarm then holds until the next restart. The old page does not say so.
- An alarm written in its own minute rings the next day.
- Missing: a sub-page that tells its owner it is gone (three pages set pointers to nullptr with `LV_EVENT_DELETE`: WC:937, :1070, :1125; plus the list :1224); in `ui_kit`
  wheels, icon pill, toast, a hold with the usual hint and vibration, a tappable info row with a chevron, the 48 px pill row.

## 7. Tests and faults

Corner cases:
- No alarm, one, four, a fifth; slot freed in the middle and used again; saved values out of range (hour 24, minute 60, days over 127), file cut off, write refused
- Next ring: now, one minute ago, in one minute, at 23:59 to 00:00, Sunday to Monday, a single day today but already over (7 days), once, all off
- Rings: twice in the same minute; two alarms in one minute; alarm and end of the timer together; alarm and snooze together; clock back by a minute, an hour; forward over the minute; the same minute a day later
- "Once" goes off when ringing, also with the list or its page open; snooze after the alarm was deleted, changed or switched off; snooze over midnight and over a tick wrap
- "Rings in": 0 s, 59 s, 60 s, 59 min 1 s, exactly 1 h, 7 days
- Ring page: 60 s without a touch; opened over an app, the lock clock, a dark display; app closed or opened below it; Stop and Snooze tapped twice
- Closed from each sub-page; deleted while its time page is open

Faults of today (details of 1 to 3 in `group-clock.md`):
1. to 3. are gone with the service: the second alarm of a minute that stayed on, an alarm missed after a long sleep, and a ring page that
   replaced another one.
4. A "Once" alarm that rings while the list or its page is open still shows "On" there, until opened again (WC:513-516 does not refresh).
5. Picking a time turns the alarm on, but the switch on the "Alarm" page below still shows off (WC:965-971).
6. Gone with the service: an alarm whose minute had just begun when the display went off was taken for passed.

## 8. Screenshots

- `alarm-0.png` only: "No alarms" and the plus. Equal in both runs.
- Missing: 1 and 4 alarms (on, off, each kind of repeat name), New alarm, Alarm, Alarm time, Repeat, all toasts, the hold, the ring page.
  Take them with `baseline/program`. Alarms can be put into the test card's `settings.json`, for example
  `"alarms":[{"flags":3,"hour":7,"minute":30,"days":62},{"flags":1,"hour":9,"minute":0,"days":65},{"flags":3,"hour":6,"minute":15,"days":42},{"flags":3,"hour":23,"minute":5,"days":0}]`.
  The clock stands still at 10:09 UTC (`tools/sim_still.c:13`), so these pages are the same each time. To ring one, move the clock with `POST /api/time`.
