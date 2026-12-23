# Self-taught rep counter: stage 0 result

Status on 2026-12-23: the stage 0 sketch is written and builds for `twatch_ultra`.
It has not been run on the watch yet, so the counting accuracy of Klio is still unknown.

## Name and location

| What | Name |
|---|---|
| Sketch | `BHI260AP_KlioRepCounter` |
| Folder | `examples/sensor/BHI260AP_KlioRepCounter/` |
| Sketch file | `BHI260AP_KlioRepCounter.ino` |
| Set logic (no hardware dependency) | `RepSetTracker.h` |
| Host test | `tools/rep_set_tracker_host_test.cpp` |
| Pattern file on the SD card | `/klio/pattern0.bin` |
| Commit | `71fa134` on `dev` |

The project itself has no working name yet.

It is a standalone sketch, not an app inside the factory firmware. Flashing it
replaces the factory firmware until the factory firmware is flashed again.

## Commands

All `pio` commands run in the `LilyGoLib-PlatformIO` checkout that sits next to this repo.
They leave `platformio.ini` and the factory build folder untouched.

Use `~/.platformio/penv/bin/pio`. The Homebrew `pio` fails on a fresh build folder
at `bootloader.bin` because its Python has no `intelhex` module.

Build:

```sh
PLATFORMIO_SRC_DIR=../LilyGoLib/examples/sensor/BHI260AP_KlioRepCounter \
PLATFORMIO_BUILD_DIR=/tmp/klio-rep-counter-build \
~/.platformio/penv/bin/pio run -e twatch_ultra
```

Flash (overwrites the factory firmware on the watch):

```sh
PLATFORMIO_SRC_DIR=../LilyGoLib/examples/sensor/BHI260AP_KlioRepCounter \
PLATFORMIO_BUILD_DIR=/tmp/klio-rep-counter-build \
~/.platformio/penv/bin/pio run -e twatch_ultra -t upload
```

Serial log:

```sh
~/.platformio/penv/bin/pio device monitor -b 115200
```

Put the factory firmware back:

```sh
~/.platformio/penv/bin/pio run -e twatch_ultra -t upload
```

Host test for the set logic, run in the sketch folder:

```sh
c++ -std=c++17 -DREP_SET_TRACKER_HOST_TEST tools/rep_set_tracker_host_test.cpp \
    -o /tmp/rep_set_tracker_test && /tmp/rep_set_tracker_test
```

Result on 2026-12-23: 25 checks passed, 0 failed.

## Build result

| | Used | Of |
|---|---|---|
| Flash | 1 170 465 bytes (18.6 %) | 6 291 456 bytes |
| RAM | 32 664 bytes (10.0 %) | 327 680 bytes |

## What was found

- LilyGoLib already boots the BHI260AP with the Bosch Klio firmware
  (`#define BOSCH_BHI260_KLIO` in `src/LilyGoWatchUltra.cpp`). No firmware swap is needed.
- SensorLib 0.5.1 has the `SensorBHI260AP_Klio` class: learning, reading and writing a
  pattern, and a recognition callback that gives the pattern id and a fractional repetition count.

Still unknown until the sketch runs on the watch:

- how accurate the count is,
- whether the sensor count keeps growing between sets or starts again from zero
  (`RepSetTracker` handles both),
- how many pattern slots the sensor has and how large a pattern is
  (the sketch prints both, and the algorithm version, to Serial at boot),
- whether recognition needs learning enabled at the same time, as one Bosch forum post says.
  The sketch keeps learning enabled; set `KEEP_LEARNING_ENABLED_WHILE_COUNTING` to `false` to test without it.

## What the sketch does

1. **Learning.** The screen shows the progress from 0 to 100 % and a hint
   (repeat the movement, not repetitive, movement too small). At 100 % the watch vibrates,
   stores the pattern on the SD card and switches to counting.
2. **Counting.** A large live repetition number with the raw value below it.
   A set ends after 3 s without a new repetition: the watch vibrates and the set is
   added to the `Sets:` line, which keeps the last five.
3. **Buttons.** `Learn` starts learning again. `Zero` drops the set in progress.
4. **Next boot.** The stored pattern is loaded, so counting starts without learning again.

## Test procedure

Pass criterion for stage 0:

- the movement is learned in under a minute,
- 4 of 5 sets of 10 repetitions are counted as 9, 10 or 11.

Steps:

1. Flash the sketch and open the serial log.
2. Repeat one movement until the progress reaches 100 %. The log line
   `learned N bytes after X s of movement` gives the learning time.
3. Do 5 sets of 10 repetitions with a rest of more than 3 s between them.
4. Read the `Sets:` line on the screen, or the `SET n: R reps (raw)` lines in the log.

Keep the serial log: it has the raw sensor counts, which show whether the rounding
or the 3 s set timeout needs tuning.

## Next steps

- Stage 1: log raw accelerometer and gyroscope data to the SD card during a real workout.
- Stage 2: the workout screen. Open decision: build it as an app inside the factory firmware
  instead of a second standalone app. The factory firmware already loads the Klio firmware,
  but its flash was about 96 % full, so the size needs checking first.
- If Klio counts badly: plan B, an own counting algorithm on the raw sensor data.
