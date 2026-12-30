# Next step: automatic rollback after a bad update

Status: **not started.** Written 2026-12-25 from reading `dev` at 0f18986; nothing here was run on a watch.
Implement on a branch from `dev`: `master` does not contain the watch firmware. Paths are relative to
`examples/factory/`. Line numbers will drift.

## Problem

The watch has two firmware slots (`app0`, `app1`), but a bad update does not roll back by itself.

- The bootloader supports it: a new image boots as "pending", and any reset before it is confirmed
  returns to the old slot (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y` in the Arduino 2.0.17 libraries).
- Arduino's `initArduino()` confirms the image before `setup()` runs. An image that then crashes in
  `setup()` or the UI is already accepted, and keeps restarting until it is reflashed by USB.
- Manual rollback (`POST /api/ota/rollback`) needs the bad image to run well enough to serve it.
- `can_rollback` accepts only a slot in state `VALID` (`spare_has_worked()` in
  `services/firmware_update/esp/firmware_slots_esp.cpp`). A
  USB-flashed image probably stays `UNDEFINED`, so rollback may be refused after the first web
  update. To be confirmed on the watch.

## Goal

A new image is confirmed after 20 s of a running UI loop. A crash, a freeze or a power loss before
that returns to the previous firmware.

## Changes

1. **Defer the confirm.** In the firmware, override the core's weak function. It is defined in a C
   file, so the linkage matters: without `extern "C"` the override is silently ignored.

   ```cpp
   extern "C" bool verifyRollbackLater() { return true; }
   ```

2. **Decide when to confirm.** Add `core/lifecycle/image_confirm.{h,cpp}`: a small platform-free unit, like
   the others in `core/lifecycle/`. Inputs: is the image pending, and the current time on each loop turn.
   The 20 s count from the first turn of `loop()`, not from boot. A failed confirm is retried after 5 s.

3. **Do it.** Next to `hw_ui_watchdog_feed()` in `loop()`, call a new `hw_image_confirm_poll()`. When
   due, it calls `esp_ota_mark_app_valid_cancel_rollback()` and logs the result.

4. **Confirm before a deliberate restart or power-off**, if `loop()` has run. Otherwise a user who
   restarts within 20 s gets the old firmware back. Call it from:
   - the restart of the power menu and of the Power app, which is one: `restart()` in `services/power/hal/power_switch_hal.cpp`;
   - `hw_shutdown()` and `hw_sleep()` (waking from deep sleep is a reset);
   - the restart in `web_transport_esp.cpp:474`, after checking what triggers it.

   **Do not use `esp_register_shutdown_handler()`.** `hw_crash_restart()` also ends in `esp_restart()`,
   so a UI freeze or a failed LVGL check would confirm the very image that just failed.

5. **Protect the way back.** While the image is pending, `FirmwareUpdate::begin()` must refuse a new upload:
   it would overwrite the only good firmware. Answer 409 with a readable reason.

6. **Fix manual rollback.** Also accept a slot in state `UNDEFINED`. `esp_ota_set_boot_partition()`
   checks the image itself and refuses an empty or damaged slot. Check first what
   `esp_ota_get_state_partition()` reports for a USB-flashed slot and for an empty one.

7. **Show it.** Add `pending` to `GET /api/ota`, document it in `docs/web-api.md`, and mirror it in
   `tools/web_mock_device.mjs`.

## Not covered

- An image that crashes only after 20 s, or only in one app, is already confirmed.
- An early confirm by a deliberate restart (change 4) proves little. If that matters, keep a marker in
  RTC memory and roll back explicitly when the next boot ends in a crash.

## Tests

Host (`tools/run_lifecycle_host_test.sh`): not pending does nothing; no confirm before 20 s; time
before the first loop turn does not count; a failed confirm is retried; a deliberate restart confirms
only after the loop has run; a crash restart never confirms.

On the watch, with a USB cable at hand and a backup made by `tools/backup_firmware.sh` in the
repository root. Install each test image through the web desktop, not by USB:

| Image or action | Expected |
|---|---|
| Good image, wait 30 s, restart | New version stays; log shows the confirm |
| `abort()` in `setup()` | Old version is back after one restart |
| Endless loop in a UI callback before 20 s | UI watchdog restarts; old version is back |
| Good image, restart from the power menu at 10 s | New version stays |
| Good image, power off at 10 s, then on | New version stays |
| Good image, second upload at 5 s | Refused with 409 |
| First web update after a USB flash, then manual rollback | Returns to the USB-flashed version |

Done when every row passes, and `twatch_ultra` and `emulator_watch_ultra` both build.
