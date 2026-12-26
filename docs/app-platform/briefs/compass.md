# Inventory: Compass (`compass`)

Read on 2026-12-26, `feat/app-platform` 9d3868c. Paths are below `examples/factory/`. `C` = `ui_compass.cpp` (723 lines).

**This app is in none of the builds we have.** It needs `USING_MAG_COMPASS`, `USING_MAG_QMC5883` or `USING_MAG_QMC6309`
(`services/board/hardware.h:269-275`). No board definition in this repository or in LilyGoLib-PlatformIO sets one; the only one
that does is the fake board of the host tests (`shell/tests/full_board/pins_arduino.h:13`). The T-Watch Ultra has only the motion sensor BHI260AP
(`docs/hardware/lilygo-t-watch-ultra.md:44`). In the built watch firmware (`main/.../twatch_ultra/firmware.elf`) there is no Compass function and the
object file is empty; the same for the pager. The code names a T-Deck V2 (`hal_interface.cpp:5428`), whose support is not in `src/`. So nobody using the
watch sees this app, it cannot be tried here, and by the plan's rule for step 3, group 7 it would stay on the adapter. See the question in `group-clock.md`.

## 1. Files

| What | Where |
|---|---|
| Heading filter | C:81-141 |
| Names of directions | C:143-148 |
| Dial, letters, needle | C:150-207, :552-637 |
| Calibration | C:50-69, :209-287, :362-427 |
| Calibration widgets | C:307-360 |
| Refresh | C:429-461 |
| Opening, closing, missing sensor | C:463-545, :708-721 |
| Values of the weather sensor BME280 | C:431-441, :651-706 |
| Sensor | `hal_interface.cpp:5426-5637`; `hal_interface.h:497-514`, :2123-2177 |
| BME280 (shared with Settings, the sensor logger and LoRaWAN) | `hal_interface.cpp:5639-5673` |
| Description | `shell/old_apps/sensor_apps.cpp:63-72`, `shell/tests/app_table.h:59`; also `services/board/left_out.h:117` |
| Picture | `src/img_compass_needle.c`; icon `img_compass` |

## 2. What a person would notice

- Without a sensor: message box, title "Compass", "Magnetometer not detected.", "OK" goes back (C:504-518).
- One page that does not scroll. Left the compass, 150 px, or 120 px on a small screen; right a column of 90 px.
- Compass: text "NE 45°" (eight directions, whole degrees, 0 to 359), a ring with 36 marks that turns, letters N E S W that move round but
  stay upright, N in the accent colour, and a needle that always points up. Starts as "N 0°". Refresh every 50 ms.
- Movement is smoothed (C:112-141): changes under 0.8° are ignored; steps of 12, 30 (over 10°) or 50 percent (over 30°); drawn from 0.5° on.
- Only with a BME280: Temp, Humi, Press, Alt, every 2 s, "--" before (C:431-441).
- **Calibration:** button "Cal", 88 × 20 px; lamp of 9 px at the top right, green calibrated, red not; bar at the bottom edge while it runs. The
  person turns the board; no text explains it. Done when X and Y each cover 20 µT, at least 80 samples came, and nothing new came for 100
  samples, about 5 s (C:20-23, :398-426). The bar goes to 70 % for the range, the rest for the quiet time.
  Z counts only from 8 µT on, else the old value or 0 stays.
- No button and no time limit ends a calibration; back closes the app and puts the old one back (C:250-259). Tapping "Cal" again does nothing.
- **Saved:** `compass.json` `{layout, x, y, z}` on flash and card; `layout` is a number for the mounting, another one makes it invalid. Once taken over from the old NVS (`hal_interface.cpp:5600-5612`).
  When saving fails the lamp stays red and the new values are used until closed (C:276-286).
- After closing nothing goes on: the sensor is put to sleep (C:490).

## 3. What it holds

- Static: widget pointers, filter (4 values) and `cal_state` (about 70 bytes). Not measured, there is no build with it.
- While open: LVGL timer 50 ms, the magnetometer in continuous mode, 50 Hz (`hal_interface.cpp:5490-5512`). No tasks, no buffers, no callback.
- About 60 widgets, 36 of them marks that LVGL draws turned with the dial.

## 4. Web and others

- None. The dial in the desktop app Sensors shows the heading of the motion sensor (`web_tools_hw.cpp:163`), not this one.
- `hw_mag_get_polar()` and `hw_mag_clear_calibration()` have no caller. Saved orders know the id; `core/app/tests/app_arranging_test.cpp` uses it as an example only.

## 5. Description under the contract

`"compass", "Compass", "Magnetometer heading, with a calibration routine.", AppCategory::Sensors, &img_compass`, `TitledPage`, `is_available` never
with `EXCLUDE_COMPASS`. No resources, no buffers, needed memory 0. The missing sensor should stay a message, not hide the app, or the look changes.

## 6. Proposed split

| Part | Content |
|---|---|
| `domain/` | `heading` (normalise, difference, name), `heading_filter`, `magnet_calibration` (ranges, progress, result) |
| `application/` | `CompassSession`: read, filter, calibrate, cancel; interfaces `Magnetometer`, `CalibrationStore`, `WeatherSensor` |
| `infrastructure/` | Those on the old hardware layer, with the simulated turning sensor (`hal_interface.cpp:5552-5565`) |
| `ui/` | `compass_dial`, `compass_screen`, `calibration_view` |

- No service: nothing else uses the magnetometer.
- The page's root is used for lamp and bar (`lv_obj_get_user_data(page_container)`, C:531). Under the contract the root's user data belongs to the
  shell, and the app gets only the content. Something is missing in `ui_kit` for things at the page's edge, or they move into the content and may sit elsewhere by a few pixels.
- The message for a missing sensor needs `create_msgbox()` in `ui_kit` (it is in `ui_tools.cpp:766`), and the app asks `AppCloser` afterwards.
  Today the page is not even made; under the contract an empty titled page is behind the box.

## 7. Tests and faults

Corner cases:
- Heading 359.6 shows "N 0°"; 337.4 and 337.5 (NW, N); jump from 359 to 1; first value; steps of 0.79 and 0.8; 10 and 30 degrees
- No reading, reading of zero fields, negative heading, overflow of the sensor, values at the 16 bit limits
- Calibration: too small a range for ever, exactly 20 µT, 79 and 80 samples, quiet for 99 and 100, Z too small with and without an old one, no reading in between
- Closed during it (old values back), after it, started twice, saving fails; file missing, damaged, other layout, old NVS value

Faults of today, all read in the code, none tried:
1. The result of switching the sensor on is only logged; the dial then stands still without a word (`hal_interface.cpp:5504-5506`).
2. The sensor's overflow flag is read and never shown (`hal_interface.cpp:5547`), so a wrong heading looks right.
3. No way to stop a calibration but to leave the app, and no explanation.
4. "Cal" and the lamp are far below the touch size of the guidelines. Made for boards with an encoder.
5. The counter for the weather values keeps its value between openings (C:33), so the first ones come after 0 to 2 s.

## 8. Screenshots

None, and the simulator cannot make any: "Compass: not in this build" (`baseline/take1.log`). A picture needs a simulator build with
`USING_MAG_COMPASS`; the simulated sensor for it exists. That would have to be made from the old code before a rewrite. Whether it builds: not sure.
