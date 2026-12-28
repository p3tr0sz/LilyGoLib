# Unit timer: Timer as an app on the contract

Read `briefs/m5-common.md` first, then `docs/app-platform/briefs/timer.md` and `group-clock.md`. `services/clock/` (countdown, recent lengths, ring page) exists; it is not changed, except for a fault you can prove with a test and
have told main about. New: `apps/timer/`; `ui_watch_timer.cpp` goes; the line of Timer leaves `shell/old_apps/clock_apps.cpp`.
What only Timer and Alarm share is in `ui_watch_clock_parts.*` (used by `ui_watch_alarm.cpp` until the next unit). Move the parts both new apps need (wheels for hours and minutes, digits) to `ui_kit/`, so that Alarm, which
starts after you, finds them ready; the old Alarm goes on working with them. The first opening of the wheels can throw `bad_alloc` in a callback of LVGL today (status file, "Known problems"): the new page must not.
The custom page uses `SubPage`; no static pointers. All states and corner cases of section 7 of the inventory are tests.
