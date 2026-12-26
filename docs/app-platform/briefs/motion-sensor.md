# Sensor (motion sensor): inventory

Paths are relative to `examples/factory`. Read at commit 9d3868c. Nothing was built or run.
On the T-Watch Ultra this is the only app of the category Sensors that is in the list. See also `thermal-camera.md`,
`max30102.md`. INA219 and Compass are left out of its build (`left_out.h`).

## 1. Files
- `ui_sensor.cpp`, 440 lines, under `#if !defined(EXCLUDE_IMU)`. The Ultra uses `:174-260, 335-360`, about 110 lines.
- Description: `shell/old_apps/sensor_apps.cpp:108-117` (shared with Wardrive, Compass, INA219, Thermal, MAX30102).
- HAL, shared with others: `hal_interface.cpp:4354` (values), `:4382` (orientation), `:4433` (read),
  `:4553-4581` (callbacks), `:4583-4666` (on and off). BMA423: `:4461-4551`.

## 2. What a person notices
Watch Ultra (BHI260, `:202-259`):
- One card as high as the page; it does not scroll and has no caption.
- Left: a round dial of 150 px with a ball of 34 px in the accent colour, with a glow.
- Right: "Roll", "Pitch", "Heading" with large numbers, one decimal, "0.0" at first.
- 10 times a second (`:337-359`): numbers and ball. Ball: right by pitch in px, down by roll x 2 in px, kept inside the dial.
  **Only on the watch** is it kept inside (`#ifdef ARDUINO`, `:353`).
- No buttons, no units, no texts for errors. Nothing is saved.
- Back closes. The sensor goes off, unless the web, the LED strip or the lock screen still use it.
- It goes on measuring with the screen dark.

Simulator: always 0.0 and the ball in the middle: nobody sets the values there.

Other boards:
- Pager (BHI260): caption "IMU", smaller dial 140/36 or 80/20 px, numbers 16 px (`:261-334`).
- T-Watch S3 (BMA423, `:363-418`): four cards, 4 times a second:
  Orientation (a light in a square, "Position": Face Up, Face Down, Top Left, ...), Motion (Steps, Activity, Step Events,
  button "Reset counters"), Gesture (Last, Taps "S 0  D 0", Motion "Move 0  Tilt 0"), Accel (XYZ, G Force, Peak).
  Reset gives a haptic and clears the counters in the HAL (`:106-110`).

## 3. What it holds
- Static: label pointers, page, timer, light (`:32-37`). They are not cleared for the BHI260 when it closes.
- Timer 100 ms (BMA423: 250 ms). No buffers, tasks or files.
- The sensor: one reference by `hw_register_imu_process()` (`:198`), given back by `:176`. BHI260 game rotation vector and
  acceleration, 50 Hz, no delay in reporting.
- The callbacks belong to the HAL and run where `instance.loop()` runs, the loop thread. Believed, not checked.

## 4. Web and other apps
- `GET /api/sensors` (`web_tool_sensors.cpp:21-66`): holds the sensor until 10 s after the last question.
  Values: `web_tools_hw.cpp:145-185`; in the simulator they are **moving**, made from the clock.
- Desktop app `web/apps/sensors`.
- Same reference count: LED strip (`ui_ws2812.cpp:952, 1085, 1109`), particles of the lock screen (`ui_main.cpp:1141, 1319, 1673`).
- `ui_sensor_logger.cpp` (403 lines, CSV files in `/sensor_logs`): **dead code**. No description names it; it is only in
  `tools/architecture_exceptions.txt:51, 265`. It is still compiled.
- Steps are another path (`hal_interface.cpp:4668` and later), used by the watch face.

## 5. Under the contract
- id `motion-sensor`, name "Sensor", category Sensors, icon `img_gyroscope`, frame TitledPage.
- summary "Motion sensor: orientation and movement."
- Old names "IMU" and "Accel" stay in `core/app/app_past_names.cpp`.
- No buffers, no minimum. Resource: the motion sensor, if the shell knows such a resource; else the service's subscription.
- `create` nullptr under `EXCLUDE_IMU`.

## 6. Split
- domain: place of the ball from roll, pitch and the free radius; text of a value; for the BMA423 the texts of activity,
  event and position (`:47-104`).
- application: none for the Ultra; reading a snapshot is enough.
- infrastructure: adapter to the motion service.
- ui: `dial_screen` (BHI260, both layouts), `movement_screen` (BMA423).
- web: could take over `/api/sensors` with the same service. Then `web_tool_sensors.cpp` also changes; it holds GNSS too.

Missing:
- **`services/motion`**: a subscription as an object (off when the last one is destroyed), a snapshot {valid, roll, pitch,
  heading, acceleration, age}, and a simulated source. LED strip, lock screen and web move to it later.
- The simulated source must keep this app at 0.0, or the picture changes. The web's moving values stay.
- ui_kit: caption font, secondary text colour, accent text and accent fill styles (now `ui_styles.*` in ui_define.h).

## 7. Corner cases and faults of today
Tests: ball at and beyond the edge in all directions, also in the simulator; numbers -180.0 to 180.0 fit the column; first
sample late; sensor absent; web holds the sensor while the app closes, and the other way round; close before the first
timer tick; 20 times open and close: count back to where it was.

Faults:
- At opening the old values of the last time show until the first new sample (`imu_params` is not cleared, `:4659`).
- Sensor not found: 0.0 for ever and no message.
- If switching on fails, the count is set to 0 although others may hold it (`:4621`).
- The sensor is switched on before the page exists, and `ui_sensor_exit` is empty (`:198, 429`): if building fails it stays on.
- "Heading" comes from the game rotation vector, without a compass: it starts anywhere and drifts. It is not a direction.
- Ball outside the dial is possible in the simulator (not with 0.0).
- 50 Hz go on while the screen is dark.

Questions for the user:
1. A message when the sensor is missing, and "--" until the first value?
2. Name "Heading" as it is, or "Turn"/"Yaw"?
3. Stop measuring while the screen is dark?
4. Delete `ui_sensor_logger.cpp`, or make it an app?

## 8. Baseline
- `sensor-0.png`: dial, ball in the middle, three times 0.0. The version in `baseline/screens` has the present accent colour.
- Not shown: a moved ball, the edge, large numbers, the layouts of other boards.
