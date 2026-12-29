# Unit display-test: button events for apps (change 9), then Display Test as an app on the contract

Folder `$B/m5-display-test`, branch `unit/m5-display-test`, base feat/app-platform at 32f299a. Simulator ports 8400-8409 only, one simulator per port at a time.
Read `briefs/m5-common.md` first (all of it holds, also "Traps found"), then `docs/app-platform/agent-rules.md`, `docs/app-platform/briefs/display-test.md` (inventory),
`docs/app-platform/briefs/contract-review.md` change 9, and in `docs/next-step-sd-apps-and-memory.md` "Behaviour" (about line 175-200) and the table line about buttons (about line 301).
Models: `apps/stopwatch/`, `apps/vibration/`, `apps/motion-sensor/`; for the lit display `services/display/` (`ScreenStaysOn`, it is there already).

## Step 1: buttons (own commits, before the app)
- `AppButton {Power, Boot}`, `ButtonPress {Click, DoubleClick, LongPress}`, `ButtonHandler` in `core/app/`, `ButtonHandler *buttons` in `AppInstance`, in the agreed form.
- The shell takes the events from the hardware's thread and passes them on on the UI thread. An event from before the app was open, or while it closes, is not passed on. A long press of
  Power always opens the power menu and the app does not hear of it. What an app does not handle (returns false) does what it does today.
- First find out who uses `hw_set_button_callback` today and what BOOT and Power do outside of Display Test (wake, dark display, other old apps that set the callback), and write it into the
  report. Nothing of that may change. In the dark a press lights the display as today and is not passed to the app as well.
- Two fast clicks within one tick are two clicks. Host tests for the queue and the rules, one LVGL/shell test that a real app gets the event, planted faults.
- Correct the plan's text where the contract now has the buttons.

## Step 2: the app `apps/display-test/`
- id `display-test`, name, icon, category and place in the list as today. Frame WholeScreen. No resources, no buffers.
- What a person notices stays: 13 patterns, caption for 2 s, tap next, hold previous, swipe right exits, BOOT click next, BOOT long press exits, keys in the simulator, the panel on the other boards.
  An up or down swipe counts as "next" today; keep it and report it, it is not decided.
- The display stays lit while the app is shown: `ScreenStaysOn`. This repairs the fault that a message box takes the light away.
- domain `display_pattern.*` without LVGL (list, wrap, rectangles for w x h; tests for gaps at the edges at every board's size), no own default group, no `LV_EVENT_ALL`, `AppContext::closer` for leaving.
- Summary: `unit/m5-help` corrects it at the same time. Use exactly its text: "Test the screen: full colours, colour bars, grey steps and grids."
- `ui_display_test.cpp` and its lines in `shell/old_apps/hardware_test_apps.cpp` go. `hw_set_button_callback` goes only if nobody uses it any more.
- "Before" pictures of what the inventory names as missing (without caption, back by hold, wrap 13 to 1, the panel of the other boards) BEFORE the change.

## Beside this unit
`unit/m5-help` changed `shell/app_host.h` and summaries, `unit/m5-alarm` is merged soon, `unit/m5-sd-card` step 2 runs. Touch only your own lines in shared lists. The coordinator says when to merge feat/app-platform.

## Report
Send a plan of step 1 (files, thread hand-over, what BOOT and Power do today) to "main" before you write its code, and go on without waiting unless told otherwise. Pictures of the app before the end checks.
