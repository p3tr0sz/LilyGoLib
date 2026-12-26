# LoRaWAN: inventory

Read at `unit/owners` 8880d31; paths are relative to `examples/factory/`. By reading only, nothing was run and no network was joined. Shared parts, questions and order of work: `group-radio.md`.

## 1. Files

| What | Where |
|---|---|
| The app | `ui_lorawan.cpp`, 1,659 lines, all of it; about 17 KB code |
| Description of today | `shell/old_apps/radio_apps.cpp:83-92`; past name `app_past_names.cpp:73`; label in the grid "WAN" (`shell/app_grid_label.cpp:20`) |
| Used directly | RadioLib `LoRaWANNode` on the global `radio`; `Preferences`; `SD` |
| Used, shared | `hw_get_gps_info`, `hw_bme_get_data`, `hw_get_monitor_params`, `hw_get_device_online` |
| Exceptions to delete | lines 30, 222, 223, 224 of `tools/architecture_exceptions.txt` |

`do_join()` (:899-920) is dead code; `start_join_async(from_auto)` is only called with false.
Not in the simulator: `-D EXCLUDE_LORAWAN` in the sibling repository's `platformio.ini`.

## 2. What a person notices

One scrolling page "LoRaWAN" with four cards (:1583-1645). No sub-pages but the shared picker for the interval.

| Card | Row | Texts |
|---|---|---|
| Status | Status | see below |
| | Config | path of the file |
| | Region | "EU868 SB0 ADR DR5"; "Fixed" instead of "ADR" when off (:1306-1311) |
| | DevEUI | 16 hex digits or "Missing" |
| | Interval | "5 min" / "90 s" |
| | Radio | "SX1262 Online" / "… Offline" (LR1121 on boards with it) |
| Session | Join | "Not joined", "Joining", "Joined", "Failed", "Config invalid" |
| | DevAddr, FCntUp | 0x%08lX, number |
| | Next | "Auto off", "Joining", "%lus" |
| Uplink Data | BME280 | "24.5C 48% 1012hPa"; **prefix "Sim "** with invented values when there is no sensor (:1040-1063). The watch has none, so always "Sim " there |
| | GPS | "lat, lon Nsat", "No fix Nsat", or "Sim …" |
| | Payload | "%u B flags=0x%02X" |
| | Last | "Sent FCnt=%lu ToA=%lums", "Downlink FCnt=…", "Failed, wait %lus" |
| | Downlink | "RX%u <hex> RSSI %.1f SNR %.1f", "RX%u MAC RSSI …", "None" |
| Control | Interval | 1 min, 5 min, 10 min, Custom |
| | Auto Uplink | switch |
| | Config / Join / Uplink / Session | "Reload config", "Join", "Send uplink", "Reset session" (press and hold, :1629) |

Other boards: buttons "Reload", "Send", "Reset" (:1619-1627).

Texts of Status: "Template created on SD", "Ready", "Config loaded", "Config invalid or SD missing", "Edit SD config first", "Joining...", "Joined: %s", "Join failed: %s (%d)", "Join in progress", "Join first", "Auto skipped: not joined", "Sending...", "Send OK", "Send failed: %s (%d), next in %lus", "Session reset", "Join task failed". Names of RadioLib's results: `state_decode` :610-650.

Rules:
- While joining, all controls are disabled and "Join" reads "Joining...". Interval, Auto Uplink and Send are enabled only when joined (:229-243).
- **Back during a join is refused**, with "Join in progress" in the status (:1565-1568).
- **Sending freezes the screen**, by hand and by Auto Uplink: `sendReceive` runs on the UI thread through both receive windows, some seconds (:1236-1300). "Sending..." is drawn before it with `lv_refr_now`.
- Choosing "Custom" keeps the value; another choice sets the next uplink anew if joined.
- "Reload config" drops the node: join again. "Reset session" also forgets the nonces.
- Reopening: nothing is joined; after "Join" the old session is taken up again.
- Auto Uplink and the chosen interval are **not saved**. Auto Uplink is off after reopening.
- With a dark screen the app goes on sending. After closing nothing runs, the radio is put to standby (:1520-1560).
- No radio: message "SX1262 radio not detected.\nPlease flash the correct firmware for this hardware." with OK, which closes the app (:711-739).

### The file on the card, `/lorawan/sx1262_otaa.cfg` (names for LR1121 :26-34)
- Missing: a template is written (:457-491). Its example keys count as valid, so "Reload config" right after accepts them.
- `key=value`; `#` starts a comment anywhere, `;` only at the start of a line; at most 191 characters per line (:514-608).
- Keys: region, sub_band, join_eui or app_eui, dev_eui, app_key, nwk_key or network_key, uplink_interval_s or interval_s (≥ 60), fport or port (≤ 223, default 10), confirmed, adr, datarate (≤ 15), duty_cycle, duty_cycle_ms_per_hour, dwell_time, dwell_time_ms, tx_power (−9..22).
- Unknown keys and values out of range are ignored without a word. Hex values may contain other characters, they are skipped. Table of regions :48-60.

### The packet (:1134-1176)
30 bytes, highest byte first: version 1, flags, temperature ×100, humidity ×100, pressure ×10, height ×10, latitude and longitude ×10⁷, GPS height ×10, speed ×100, satellites, year−2000, month, day, hour, minute, second, battery. Missing values: INT16_MIN, UINT16_MAX, INT32_MIN, 0 (date), 255 (battery). **Servers decode it: it must stay the same to the byte.** With the first uplink a link check and the network's time are asked for.

## 3. What it holds

| What | Size | Where |
|---|---|---|
| `LoRaWANNode` | not looked up, holds 16 bytes of nonces and about 300 bytes of session | heap, until closing or reload |
| Session | about 300 bytes | `RTC_DATA_ATTR` (:139): survives a restart and deep sleep, not power off (not sure about each kind of reset) |
| Nonces | 16 bytes | Preferences, namespace `lwsx1262`, key `nonces` |
| Task "lwJoin" (:965) | stack 8,192 internal, core 0 | only while joining; holds `lockSPI` through the whole join (:864-876) |
| Timers | 1 s for labels and Auto Uplink (:1644) | samples every 2 s (:1509) |
| Radio | – | `lora_app_resources` |
| Statics | about 330 bytes | must become members; the RTC memory cannot be one, see 6 |

The receiver for positions is not a resource of this app and is not switched on by it (not sure who does; probably "No fix 0sat" unless something else uses it).

## 4. Others that touch the same thing

- No web route, no event, no rule. The desktop's LoRa answers 503 "Close LoRaWAN on the watch to use it here".
- LoRa Hub, Sub-G, Walkie and the desktop's LoRa use the same chip and set their own parameters when they start. This app leaves its own behind.
- LoRa Hub's choice of the antenna (`antenna_rf_switch_to_usb`) stays switched and is used here too, without being shown.

## 5. Description under the contract

- id `lorawan`, name "LoRaWAN", RF, summary and icon as today, `TitledPage`, `lora_app_resources`, `is_available` `board_has_lora_radio`.
- Buffers: none of size. Lines of the file and the packet fit on the stack or in members.
- `min_largest_internal`: one piece of 8 KB for the task plus reserve, about 10 KB. If sending moves to the same task, one task is enough for both.

## 6. Proposed split

| Part | Content |
|---|---|
| `domain/` | config (parser, template, regions, limits), packet, interval and times, state of the session with all texts |
| `application/` | `LorawanSession`: load, join, send, auto, reset, reload, close; interfaces: config file, node, key store, samples, clock |
| `infrastructure/this_watch/` | RadioLib node in one worker task, SD, Preferences, RTC memory behind a store, sensors |
| `infrastructure/simulator/` | a network that accepts, refuses, or stays silent, with a chosen delay |
| `ui/` | one page, one file per card if needed; names of buttons per board |

- A task instead of the UI thread also frees the web desktop's access to the card during sending.
- **Closing while joining:** `activateOTAA` cannot be stopped. The contract asks for closing from every state within a limit. The worker must outlive the screen: the app closes, the worker ends the join, stores the nonces, and only then gives the radio back. That needs a resource which stays taken after the app is gone: not in the contract, stop and report.
- Missing in `ui_kit`: message box, hold on a row (`ui_require_hold`), pill/action row, picker as already there.

## 7. Corner cases that need a test, and today's faults

Tests: each key of the file, both names, limits, comments, missing keys, too long line, no card, card pulled out; packet compared byte by byte with a stored one, with and without each value; join accepted, refused, silent; session taken up again; nonces stored after a failed join too; sending with and without answer; duty cycle error of RadioLib; Auto Uplink skipped; reset during nothing; closing in each state; 32-bit time running over.

Faults:
1. Invented temperature and position are really transmitted, without a mark in the packet.
2. Example keys count as valid.
3. `sub_band` is cut to 8 bits without a check; errors in the file are not named.
4. During a join the test for the card may fail after 100 ms (`LilyGoWatchUltra.cpp:627`), because the join holds the bus (not sure).
5. "Reset session" forgets the DevNonce; a server that remembers it may refuse the next join until the numbers are higher.
6. Sending holds the UI thread without `lockSPI`, unlike the join. Safe today only because everything else on that thread waits (not sure about the web task).

## 8. Baseline pictures

None, the app is not in the simulator build. Needed: no radio; template created; config invalid; ready; joining; joined with values; interval picker; reset while holding. Way to get them: `group-radio.md`, "Pictures".
