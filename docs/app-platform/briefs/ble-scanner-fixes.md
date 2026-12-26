# unit/ble-scanner: what to fix after the first review (of 1a18d65)
Verdict: not to be merged yet. The reviewer's trial merge with all tried fixes is in /private/tmp/review-ble-scanner/merged (read it, do not change it).

SERIOUS 1. The S3 and pager simulators do not link: apps/ble-scanner/ui/watch_screen.cpp:24,69,81 is compiled for every board but uses ui_push_page and ui_create_menu_row, which only the Ultra has.
- Those boards keep BoardScreen (cards Overview, Controls, Nearby Devices, Selected Device). The app must not be left out there.
- Fix: the body of watch_screen.cpp inside #if defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(LVGL_HOST_TEST), as in Monitor's memory_page.cpp. Not FACTORY_WATCH_UI (structure check).
Merge unit/other-boards (a6dd256) first, or feat/app-platform once it contains it. In that merge:
- ui_kit/cards.h: keep other-boards' signal row and add ui_create_menu_row.
- ui_caption_font is a function there. Remove the variable and the UI_FONT_CAPTION macro at ui_kit/theme.h:20,36 and the definitions at ui_tools.cpp:1379,1382. Keep UI_FONT_CAPTION in ui_define.h as a6dd256 has it. Use ui_caption_font() from ui_kit/fonts.h in ui/look.cpp:37. Make it a function in ui_kit/tests/lvgl/plain_widgets.cpp:13.

MINOR
2. application/scanner.cpp:98-101: tick() fetches the devices before it takes the end, so the status can say "39 found" beside a list of 40. Take the end first, then fetch, then finish(). With a test.
3. Scanner::heard() without its mutex passes every test. Add the app's domain/, application/ and tests/*_test.cpp to the thread sanitizer program in tools/run_lifecycle_host_test.sh:57.
4. tests/lvgl/watch_screen_test.cpp:97: only the first row is ever tapped. Add a test that taps the second.
5. ui_kit/tests/lvgl/app_on_page.h:75: closes_properly() also compares the number of timers and the children of the top and system layers. Leaked LVGL memory needs a counter in lvgl_memory.cpp: do it if it stays small and test-only, otherwise say so.
6. tests/lvgl/open_scanner_screen.h:95: gives_up_without_a_scan() returns true at once on LVGL 9.5. It must print that it was skipped.
7. docs/web-api.md:236: GET /api/ble/scan can answer 503 busy without memory, and the ble.scan event is then left out. bluetooth_scan.h:80: name the time limit of start() (by reading about 13 s on the UI thread if the chip does not answer while a background scan starts). Say whether the old app could hold the UI thread as long; if this is new, stop and tell the coordinator.
8. Rule 3 in bluetooth_scan.h (listeners are called without a lock of its own) has no test: add one if it is simple, otherwise say why not.

NOT in this unit (the coordinator lists them as known problems): the NimBLEScan::stop() race in the library, web_spawn() that throws, both web workers taken by Sentinel and a desktop scan. Also not: the four old flaws the user decided on (accented names, 24-of-48 hint, "Seen: n adv", failed desktop scan) and the rename to ble-scan.

CHECKS: run_checks.sh, LVGL tests on 9.6 and 9.5, simulators emulator_watch_ultra, emulator_twatchs3, emulator_lora_pager, API test, screen test. BoardScreen has not been looked at yet: open the app on the S3 and the pager simulator and take one picture each (before the fixes there was no simulator that linked). Firmware twatch_ultra, twatchs3 and tlora_pager. One-line commit messages, no trailer. Report the commit and the results of each check.
