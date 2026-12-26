# Help: inventory

Paths are relative to `examples/factory`. Read at commit 9d3868c. Nothing was built or run.

## 1. Files
- `ui_help.cpp`, 81 lines: the whole app.
- Description: `shell/old_apps/tool_apps.cpp:88-97` (shared with Power, Settings, Monitor, Terminal and others).
- Built only where `FACTORY_WEB` is set and `EXCLUDE_NUCLEO_TOOLS` is not (`ui_help.cpp:10`, `tool_apps.cpp:88`):
  the watch and the simulator. On other boards the description stays, with no code.
- No part of hal_interface.cpp, ui_main.cpp or web_tool_*.cpp belongs to it.

## 2. What a person notices
- One page, title "Help". No buttons, no sub-pages, no errors, nothing to tap.
- A list of every app in the registry, in the order of `apps/app_list.cpp`, not in the person's own order
  (`ui_help.cpp:20-22`). Each app: a box with its name and, below, its summary, wrapped (`:22-36`).
- Apps left out of the build or without their hardware are not listed: `app_catalog()` holds the available ones only.
- Box: full width, height by content, pad 8, 2 px between name and summary; 6 px between boxes (`:24-28, 63`).
- The boxes sit in a second container that scrolls by itself inside the page (`:60-64`).
- **Look: white boxes and dark text**, LVGL's default light theme (`src/lv_conf.h:697`, theme set at
  `ui_main.cpp:1929`). Every other page is dark. The baseline picture shows it; not seen on the real watch.
- "No help entries found." when the list is empty (`:39-44`). Cannot happen: Help itself is in the list.
- Back: swipe or back key closes the page (`:47-53`). It opens at the top each time. Nothing is saved.
- Nothing goes on after closing.

## 3. What it holds
- Static pointers `page_container`, `list_cont` (`:12-13`).
- About three widgets per app; the watch lists about 40 apps, so about 120 widgets in LVGL's pool.
- No timers, tasks, files, radios or buffers.

## 4. Web and other apps
- No route and no event. The web desktop's "?" has its own text, `web/help.txt` (said in `ui_help.cpp:5`).
- The same summaries are the hints in the app list (`ui_app_list.cpp:341-346`): changing one changes both.

## 5. Under the contract
- id `help`, name "Help", category Tools, icon `img_tools`, summary "What each app does — this screen."
- Frame TitledPage. No resources, no buffers, no minimum of memory.
- `create` is nullptr where the web part or the extra tools are left out, as today.

## 6. Split
- domain: nothing worth a file; a list of {name, summary} is enough.
- application: none.
- infrastructure: where the list comes from (see "missing").
- ui: `help_screen.cpp/.h`, builds the list.
- web: none.

Missing:
- **The list of apps.** An app may not include `shell/app_catalog.h`, and `AppContext` has only `memory` and `closer`
  (`core/app/app_description.h`). `core/app/app_registry.h` may be included, but nobody hands the app the registry.
  Proposal: a small service with the list of installed apps, or a `const AppRegistry &` in AppContext.
- **Plain light boxes.** `ui_create_card` is dark, so to keep today's look the app makes plain `lv_obj`s itself.
- The nested scroller: on a TitledPage the page scrolls already. Keeping the inner container keeps the
  picture (its border and pad are visible); check the page's height is fixed, or `flex_grow` gives 0.

## 7. Corner cases and faults of today
Tests:
- One box per available app, in registry order; an app that is not available is not listed.
- A summary of two and more lines wraps; the letter "—" and other non-ASCII letters show.
- Scrolling to the last app; opened and closed 20 times; low LVGL memory while building.

Faults:
- Some summaries do not fit the app (Help only shows them; the text is in the description of each app):
  - Power: "Battery charge, voltage and power-management details." The app has three buttons only.
  - Display Test: "... gradients and touch points". There is no touch-point test.
  - SD Card: "capacity, free space and mount state". Free space is not shown.
  - QR Code: "from text you enter". The watch also has a picker.
  - MAX30102: "Heart-rate and SpO2 readings". It shows raw values only (not on this watch).

Questions for the user:
1. Keep the white look, or the dark cards of all other pages?
2. May the wrong summaries be corrected?
3. Registry order, or the person's own order of apps?

## 8. Baseline
- `help-0.png`: the top of the list (BLE Scanner, NFC, NFC Card, ...).
- Not shown: the rest of the list. The script scrolls at x=490 and the list is at x=24..478, so nothing moved.
  Take more pictures with a scroll inside the list **before** the rewrite.
