# Display Test: inventory

Paths are relative to `examples/factory`. Read at commit 9d3868c. Nothing was built or run.

## 1. Files
- `ui_display_test.cpp`, 417 lines: the whole app (`ui_factory_enter`, `ui_factory_exit`, `ui_factory_main`).
- Description: `shell/old_apps/hardware_test_apps.cpp:23-28` (shared with Vibration, I2C Scanner).
- `hw_set_button_callback`: `hal_interface.cpp:5794-5805`; button events come from `src/LilyGoWatchUltra.cpp:76-92`.
- `set_low_power_mode_flag`: gone since `unit/dark-apps`. The app calls `keep_display_lit_while_shown()`
  (`shell/lit_while_shown.h`) instead.
- All boards. Watch and other boards differ by `FACTORY_WATCH_UI`.

## 2. What a person notices
Patterns (`:16-30`), always starting with the first (`:301`), wrapping both ways (`:81`):
Black, White, Red, Green, Blue, Cyan, Magenta, Yellow, Gray 50%, RGB Bars, Gray Steps, Grid, Checker.
- Bars: 8 columns white, yellow, cyan, green, magenta, red, blue, black (`:151-161`).
- Gray: 16 columns, 255*i/15 (`:162-168`).
- Grid: lines 1 px each 32 px, every second one white, others 0x334155 (w>h); else 24/48 px (`:169-179`).
- Checker: cells of 44 px (w>h), else 36, the first one black (`:180-190`).

Watch (`:317-353`):
- Whole screen, no title. Caption at the bottom: "01/13  Black" (format `%02d/%02d  %s`) and
  "Tap: next  •  Hold: previous / Swipe right: exit" in two lines.
- Caption hides after 2 s and comes back with each step (`:46, 54-61, 87`).
- Tap: next. Press and hold (LVGL's long press, 400 ms): previous. No second step when lifting after a hold,
  because the tap is `LV_EVENT_SHORT_CLICKED` (`:204-217`).
- Swipe right: exit (`:346-350`). An up or down swipe counts as a tap: the object neither scrolls nor passes gestures on.
- BOOT button: click = next, long press = exit, double click = nothing (`:259-266`).
- Keys (simulator): right, down, space = next; left, up = previous; ESC = exit; h = caption on/off (`:223-229`).
- The screen stays on while the app is open (`:297`, `:120`).
- No haptic, no sound, nothing saved, no errors. Nothing goes on after closing.

Other boards (`:355-401`):
- Panel of 84 px at the bottom: title and four buttons: left, right, eye (hide), close.
- A tap shows the panel first when hidden, else next. Hold: panel on/off. Encoder: long press exits.
- The panel stays until hidden.

## 3. What it holds
- Static: 4 pointers, 4 buttons, 2 groups, 2 timers, index, two atomics (`:33-49`).
- Timers: 20 ms poll of the button events (`:404`), 2 s caption, one per showing (`:318`).
- Own `lv_group`, made the default; the previous one is put back (`:298-300, 105`).
- The BOOT button callback, global (`:405`, given back at `:93`). Called from another thread, so it only sets atomics.
- No buffers: patterns are drawn straight into the layer (`:129-192`). No files, tasks or radios.
- The test object is made on the active screen, not on the parent (`:307`).

## 4. Web and other apps
- No route, no event. No other app opens it.
- The keep-awake flag is shared: Music Eyes, NFC (`ui_nfc.cpp:539`), PN532, WS2812, the touch guide and
  message boxes (`ui_msg.cpp:20,31,100`) set the same plain flag.

## 5. Under the contract
- id `display-test`, name "Display Test", category Tools, icon `img_test`.
- Frame **WholeScreen**. No resources, no buffers, no minimum of memory.
- Past name "DisplayTest" is in `core/app/app_past_names.cpp`; nothing to do.

## 6. Split
- domain `display_pattern.*`: list of patterns, step with wrap, and the rectangles of a pattern for a size w x h
  (a callback per rectangle). No LVGL, so host tests can check bars, grid and checker, and gaps at the edges.
- application: none.
- infrastructure: button events and staying awake, unless the shell takes both.
- ui `display_test_screen.*`: draws, caption, steps. Second screen file for the boards with the panel.
- web: none.

Missing:
- **Buttons.** The contract has none yet. The agreed form is in the plan under "Behaviour" and in `contract-review.md`, change 9: Power
  and BOOT, and click, double click and long press. This app needs it, so that unit comes first.
- **Keep the screen on**, counted: today's flag is not counted (see faults). A resource in the
  description, or an object that gives it back when destroyed.
- **Keys and encoder** need the page's group from the shell; the app may not make its own default group.
- `LV_EVENT_ALL` (`:315, 391`) is forbidden: register each event by itself.
- Caption font (`UI_FONT_CAPTION`) is in ui_define.h, not in ui_kit.
- Exit from the app itself (ESC, BOOT long press, close button): `AppContext::closer` is enough.

## 7. Corner cases and faults of today
Tests:
- Wrap 13 -> 1 and 1 -> 13; two fast clicks of the button within 20 ms count as two steps.
- Hold, then lift: one step back only. Hold, then swipe right: decide by today's behaviour (step back, then exit).
- Caption timer: a step at 1.9 s shows the caption for another 2 s; closing with the timer running.
- A button event just before closing is not taken by the next opening (`:302-303, 118-119`).
- Screen stays on for longer than the sleep time; goes to sleep again after closing.
- Opened and closed 20 times: group, callback and flag are as before.

Faults:
- The keep-awake flag is not counted: a message box closed over the test sets it back, so the screen may go dark
  (`ui_msg.cpp:20,31,100`). By code, not tried.
- The summary promises "touch points"; there is no such test.
- An up or down swipe steps to the next pattern.

Questions for the user:
1. Correct the summary, or add a touch test later?
2. Is an up or down swipe as "next" wanted, or only a side effect?

## 8. Baseline
- `display-test-0.png` to `-12.png`: all 13 patterns, each with the caption (the script's swipe counts as a tap).
  Example: `-9` is "10/13  RGB Bars".
- Not shown: pattern without caption, going back by holding, the wrap from 13 to 1, the panel of other boards.
