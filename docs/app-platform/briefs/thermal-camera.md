# Thermal: short inventory

Paths are relative to `examples/factory`. Read at commit 9d3868c. Nothing was built or run.

**Not in the list of the T-Watch Ultra.** It is compiled in, but `is_available` is `board_has_external_i2c`
(`shell/old_apps/sensor_apps.cpp:85-94`), and the Ultra has no external I2C (`src/LilyGoWatchUltra.cpp:1109`).
In the simulator `board_has_external_i2c()` is true (`services/board/hal/board.cpp`), so it shows there.

- File: `ui_thermal.cpp`, 787 lines. id `thermal-camera`, category Sensors, icon `img_temperature`.
- The library for the MLX90640 was not found among the installed ones, so today every build shows only a message
  (title = app name), "OK" goes back to the list:
  "MLX90640 is not built into this board; an external thermal camera is required.
  MLX90640 support is not enabled in this firmware."
- With the library: I2C address 0x33 at 100 kHz, 4 pictures a second, timer 250 ms; values CENTER, MAX, MIN, AVG; marks for the
  hottest and coldest point; button Retry; texts "MLX90640 not found", "EEPROM/Mode/Res/Rate/Frame %d @100k", "Ready @100k",
  "Live @100k", "No valid thermal data", "No RAM for thermal".
- Buffers then: picture 160x120 RGB565 38,400; frame 3,072; frame data 1,668; EEPROM 1,664; and the calibration table. PSRAM first.
- Baseline: `thermal-0.png` is the message. Nothing else can be seen without the hardware.

Under the contract: TitledPage; the buffers above as Large; resource: the external I2C bus. Missing: a message with "OK" that
closes the app (`create_msgbox` is in ui_define.h), and a service for the external bus.

Proposal: do not rewrite it with the apps of the watch; nothing of it can be tested here. Leave it on the adapter.
Question for the user: keep it at all, since no build has the library?
