# Unit sensor-signal: the step sensor's signal line stays high for ever, so no step arrives (found on the watch on 2026-12-29)

Folder `$B/sensor-signal`, branch `unit/sensor-signal`, base 55095fe. Simulator ports 8440-8449. The general rules in `briefs/m5-common.md` hold.

## The fault, measured on the T-Watch Ultra with a throwaway build (`$B/steps-probe`, uncommitted diff there, 32f299a)
- The user walked: 0 steps in the app Steps. The sensor accepts STEP_COUNTER.
- SENSOR_INT is a level line, active high. `src/LilyGoWatchUltra.cpp` (and `LilyGo_LoRa_Pager.cpp`) listen to its RISING edge only and call `sensor.update()` once for it.
- After the start: one signal, `update()` ok, and the line stays high for good. Interrupt status is 0x21: bit 0x20 (BHY2_IST_MASK_STATUS), an answer in the status channel. SensorLib switches the interrupt for it on
  (`BoschSensorBase.cpp` initImpl clears BHY2_ICTL_DISABLE_STATUS_FIFO), but `bhy2_get_and_process_fifo()` reads the status channel only for bit 0x40, and host_intf_ctrl reads back 0x00, so the async channel is not on.
  No later step raises an edge any more. The first event (total=0) arrived only when the line was polled.
- With `BHY2_ICTL_DISABLE_STATUS_FIFO` set in the host interrupt control after `sensor.begin()`: line before=1, after=0, event total=0 arrives at once.
- A second way to the same end, only read: `bhy2_get_and_process_fifo()` takes the status once; what arrives while it reads stays behind, the line stays high, no new edge.

## What to build
1. In our library (`src/`), for the Ultra and the pager, one shared piece and no copy: after `begin()` the status answers no longer raise the line (check the return codes, log a failure), done BEFORE the sensor is reported
   as online and the interrupt is attached. Find out who relies on the status interrupt (commands read their answer by polling the register? Klio? meta events?) and prove from the driver that nobody does.
2. In both loops: when the line is still high after a read, or high without a signal, read again; not in every pass without end (a pause, about 20 ms at first and longer when it does not help), and one line in the log when it does not
   go low after many tries. Decide it in a small class without hardware, with host tests: edge, edge lost, data while reading, line stuck, read that fails, sensor not there.
3. Order at the start: online flag, remap and attachInterrupt run in a background task; the UI thread may use the sensor as soon as the flag is set. Set the flag last.
4. Do not patch SensorLib in `.pio`. Say in the report what should be told upstream.
5. Look at who else suffers: Sensor, Compass, Presence, motion, sleep (`watch_was_asleep()`), and the known problem "After light sleep the BHI260 is read only if the step counter is on ... its interrupt line may stay high" in
   the status file: is it solved by this? Then say so. Why did Sensor work on the watch on 2026-12-27?
6. Keep a permanent, cheap way to see this next time: a line in the log when counting starts is there already; add the first step report after the start, once.

End checks: run_checks, LVGL on both versions, three simulators, firmware for twatch_ultra and tlora_pager with sizes. The coordinator tries it on the watch.
