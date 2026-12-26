# Group "system": Help, SD Card, Display Test, Power, Sensor (and Thermal, MAX30102)

One file per app: `help.md`, `sd-card.md`, `display-test.md`, `power.md`, `motion-sensor.md`, `thermal-camera.md`, `max30102.md`.
Paths are relative to `examples/factory`. By reading only, at commit 9d3868c.

## On the watch
- Help, SD Card, Display Test, Power, Sensor: in the list. The log of the runs on the real watch (device/run/serial.log) shows all five
  opened, and neither Thermal nor MAX30102.
- Thermal and MAX30102 are not in its list. Leave them on the adapter. Compass and INA219 are not in its build.

## To be built first
| What | Where | Needed by | Others with the same need |
|---|---|---|---|
| Menu row (comes with `unit/ble-scanner`) | ui_kit/cards.h | Power | many |
| Hold with a hint as toast; toast | ui_kit | Power | power menu, others |
| Message box | ui_kit | Power (ship mode), Thermal | many |
| Caption font, secondary text colour, accent text and fill | ui_kit/theme.h | Sensor, Power, Display Test | all |
| Haptic | service | Power, Sensor (S3) | all |
| Keep the screen on, counted | service or resource | Display Test | Music Eyes, NFC, PN532, WS2812, message box |
| Button events with BOOT, click and long press | shell, core/app/app_instance.h | Display Test | not looked at |
| Keys and encoder: the page's group | shell | Display Test | other boards |
| `services/power` and the last screen | service, shell | Power | power menu, low battery, web reboot |
| `services/storage` | service | SD Card | Files, web, Settings |
| `services/motion` | service | Sensor | web, LED strip, lock screen |
| List of installed apps | context or service | Help | none |

`ui_kit/theme.h` in `unit/ble-scanner` may already bring the secondary colour. Not checked.

## At the same time
Separate source files, so these can go in parallel once their row above exists:
- **Sensor**, **SD Card**, **Display Test**: three agents, no file in common except the lists below.
- **Help** and **Power**: both change `shell/old_apps/tool_apps.cpp` (their descriptions leave it). Two agents only if the
  coordinator merges one after the other; the lines are far apart (37-42 and 88-97).

Every app touches a few lines of:
- `shell/tests/app_table.h` (its row: no old entry any more; lines about 83, 104, 143, 224, 230),
- `tools/architecture_exceptions.txt` (its lines go away),
- `tools/run_app_table_host_test.sh`, `tools/run_lifecycle_host_test.sh` (they name each new app file),
- `docs/testing-coverage-map.md`.
`apps/app_list.cpp` needs no change if the description keeps its name.

Services touch files of others. Do these one at a time:
- storage: `web_core.cpp`, `web_transport_esp.cpp`, `ui_sd_manager.cpp`, `hal_interface.cpp`
- power: `ui_main.cpp`, `web_core.cpp`, `web_transport_esp.cpp`, `hal_interface.cpp`
- motion: `web_tools_hw.cpp`, `hal_interface.cpp`; later `ui_ws2812.cpp`, `ui_main.cpp`
A first version may only wrap the HAL and leave the other users as they are. Then no foreign file changes.

Order by effort and risk: Help (after the list of apps), Sensor, Display Test (waits for buttons), SD Card, Power last (it can turn
the watch off; needs the real watch for the check of the hold).

## Faults of today that matter most
1. Power: a hold row without memory for its state acts on a plain tap (`ui_kit/hold_to_confirm.cpp:156-157`).
2. Power: the fix of "short back swipe restarts the watch" is merged, but not checked on the real watch.
3. Power: nothing looks for a running update, transfer or recording.
4. SD Card: a full card gives "Done" and a wrong speed; the bus speed shown is not the real one.
5. SD Card: the app unmounts under other users; mount and test stop the whole UI, without a loader.
6. Display Test: a message box over the test may let the screen go dark (flag not counted).
7. Sensor: values of the last time at opening; 0.0 for ever without a sensor; "Heading" is no direction.
8. The last screen exists three times: `ui_power.cpp:134`, `ui_main.cpp:288`, `ui_main.cpp:1608`.
9. Mounting the card exists three times: `ui_sdcard.cpp:297`, `web_transport_esp.cpp:391`, `ui_sd_manager.cpp:118`.
10. Five summaries promise what the app does not do (list in `help.md`).
11. Dead code: `ui_sensor_logger.cpp`, 403 lines.
All others are in the file of the app.

## Questions for the user
The first ones change what a person sees; the rewrite keeps today's behaviour until they are answered.
1. Power: Sleep acts on a plain tap and the watch starts anew when it wakes. Hold for it too?
2. Power: warn or refuse during an update, a transfer or a recording?
3. SD Card: show free space, the real bus speed, and a loader during mount and test?
4. Help: keep the white boxes, or dark like all others? Order as in the person's own list?
5. Correct the five wrong summaries?
6. Sensor: message without a sensor, "--" until the first value, other name for "Heading", pause with a dark screen?
7. Display Test: is an up or down swipe as "next" wanted?
8. Delete the sensor logger? Keep Thermal and MAX30102, which no build supports?

## Baseline pictures to take before the rewrite
- Help: the rest of the list (scroll inside x=24..478).
- Display Test: one pattern without the caption, one after a hold, the wrap from 13 to 1.
- Power: the hint, the fill half way, the power menu (F2).
- SD Card: "Mount failed" after a tap on "Mount card".
Mounted card, moving ball and last screens cannot be had from the simulator as it is, or end it.
