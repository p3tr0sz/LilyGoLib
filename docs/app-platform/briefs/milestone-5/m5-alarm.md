# Unit alarm: Alarm as an app on the contract

Read `briefs/m5-common.md` first, then `docs/app-platform/briefs/alarm.md` and `group-clock.md`, and `apps/timer/` as the nearest model. Base: unit/m5-timer at a9e2641, which is reviewed and is merged into feat/app-platform
before you. `services/clock/` (alarms, snooze, missed alarms, ring page) exists; it is not changed, except for a fault you can prove with a test and have told main about.
New: `apps/alarm/`; `ui_watch_alarm.cpp` and `ui_watch_clock_parts.*` go, with their lines in `shell/old_apps/clock_apps.cpp` (which goes too, if it is empty then) and in the lists.
Wanted differences for a person, and only these:
1. **Snooze** (decided by the user on 2026-12-26): while an alarm is snoozed, the Alarm page shows it (which alarm, when it rings again) and it can be cancelled there. Deleting, switching off or changing that alarm ends its snooze.
   Propose the look with a picture before you finish it: main asks nothing back unless something is unclear.
2. Fault 4 of the inventory: a "Once" alarm that rings while the list or its page is open shows "Off" afterwards.
3. Fault 5: picking a time turns the alarm on, and the switch on the page below shows it.
4. A change that was not saved is said, with the words other pages use for it. The alarm then holds until the restart, as the service does.
An alarm is the thing a person relies on in the morning: every way in which one could silently not ring, or be shown on while it is off, is a test. That includes: opened from the corner of the watch face and from corners saved as
"Clock Tools", the four slots and their order in `settings.json` as before, also for a file written by the old firmware.
The first opening of the wheels must not need memory in a callback nobody guards (status file, "Known problems").
