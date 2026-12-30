# T-Watch Ultra: web API v1

The HTTP and WebSocket API the watch serves to its web desktop (`web-roadmap.md`). The mock watch `examples/factory/tools/web_mock_device.mjs` implements it on the PC; `examples/factory/tools/web_api_test.mjs` checks any server (mock or watch) against it.

## Conventions

- JSON in and out, UTF-8. File contents are raw bytes.
- Errors: HTTP status + `{"error":"<code>","message":"..."}`. Codes: `bad_request` 400, `unpaired` 401, `pairing_closed` 403, `not_found` 404, `conflict` 409, `too_large` 413, `locked` 429, `sd_missing` 503, `write_failed` 500 (such as a full card; what was there before is unchanged), `read_failed` 500 (it is there and could not be read whole), `busy` 503 (a radio, a tool or the card is in use on the watch).
- **public** routes work before pairing; all others need the session cookie, else `401 unpaired`.
- A route listed for a later phase answers `404 not_found` until its capability is in `/api/caps`.

## Pairing

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/auth` | public | → `{paired, method:"pin"}` |
| `POST /api/auth/pair` | public | `{pin}` → `{ok:true}` + `Set-Cookie: session=<token>; Path=/; Max-Age=7776000; HttpOnly; SameSite=Strict`. Wrong PIN: `401 bad_pin`. 5 misses: `429 locked` with `retry_ms`, for 30 s. Pairing not open on the watch: `403 pairing_closed` |
| `POST /api/auth/logout` | paired | `{all?:bool}` → `{ok, revoked}`. `all` ends every session, including this one |

**Pairing window.** Pairing works only while the watch shows **Settings › Web desktop**: opening that page opens pairing with a **new** 6-digit PIN, leaving it closes pairing. Whoever pairs must be holding the watch. The PIN is never sent over HTTP (the watch also logs it to its serial port). Sessions are kept on the watch's flash (`/ffat/.web/state.txt`) and expire after 90 days unused; Settings › Web desktop › Forget browsers ends them all.

## System

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/caps` | public | → `{api:1, board:"twatch-ultra", fw:"<version>", caps:[...]}` |
| `GET /api/device` | public | → see below. Without pairing only `board`, `fw`, `battery`, `theme`, `sd.present` |
| `POST /api/time` | paired | `{epoch, offset_min?, tz?}` → `{ok}`. `epoch` is UTC seconds; `offset_min` the UTC offset the watch shows (it has no DST rules, so the desktop sends the current one); `tz` an IANA name kept for display. The desktop sends the browser's clock when the watch's is not synced |
| `GET /api/settings` | paired | → `{brightness, screen_timeout_s, web_idle_off_s}`. `brightness` 0–100 (mapped to the display's levels, so a value may come back ±1; 0 is the dimmest level that can be read, never off), `screen_timeout_s` 0–255, `web_idle_off_s` 0–86400 |
| `PATCH /api/settings` | paired | any subset of those fields → the full settings. Out of range: `400`. Publishes `settings.changed` |
| `POST /api/system/reboot` | paired | → `{ok}` |

`GET /api/device`:

```json
{ "board": "twatch-ultra", "fw": "1.4.0+web.1", "uptime_s": 812,
  "battery": { "percent": 76, "charging": false, "mv": 3968 },
  "sd": { "present": true, "mounted": true },
  "flash": { "total": 8257536, "free": 102400 },
  "net": { "mode": "sta", "ssid": "home", "ip": "192.168.1.50", "rssi": -58, "host": "watch.local" },
  "time": { "epoch": 1762369200, "offset_min": 60, "synced": true, "tz": "Europe/Warsaw" },
  "mem": { "heap_free": 182000, "psram_free": 6100000 },
  "theme": { "accent": "#00d4aa", "accent_dim": "#009977", "card": "#1a1a1a", "track": "#333333", "name": "Mint" } }
```

`theme` is the watch's colour preset; the desktop and the rescue page use its colours, and follow a change live through the `theme` event.

## Screen, input and display (P3)

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/screen?format=rle565\|rgb565` | paired | the screen as it is now (screen and top layer, from an LVGL snapshot). Headers `X-Width`, `X-Height`, `ETag` (a hash of the frame); `If-None-Match` with the same frame → `304`. `rle565` (default): runs of `[count u16 LE][colour u16 LE]` row by row, count 1–65535 (a watch face is about 20–45 KB instead of 400 KB). `rgb565`: raw little-endian pixels. No PNG: the browser makes images itself |
| `POST /api/input` | paired | `{type:"tap", x, y}`, `{type:"long", x, y}` (held 0.9 s; longer if the UI stands still meanwhile, as that does not count as holding), `{type:"swipe", x, y, x2, y2}` (about 0.2 s), or `{type:"button", name:"wake"\|"power_menu"}` → `{ok}`. Coordinates in screen pixels; outside the screen → `400`. Played through a second LVGL pointer device, so the watch UI treats it like a finger |
| `POST /api/display` | paired | `{on?, brightness?}` → `{ok}`. `on:false` turns the display off at once, also over an app that stays lit (the watch stays awake; the next touch or button lights it in the same place and presses nothing); `on:true` wakes the screen; `brightness` 0–100 changes it live without saving it, and lights a dark display at that level, as `brightness` in `PATCH /api/settings` does. 0 is the dimmest level that can be read; only `on:false` turns the display off |

## Desktop install (P3)

The watch keeps its desktop on the card up to date by itself (`web-roadmap.md`, "Getting the desktop onto the card"); these routes show and start it. Capability `desktop.install`.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/desktop` | paired | `{installed, wanted, zip_on_card, state, source, run, progress: {done, total}, error}`. `installed`: version in `/sd/web` or `null`; `wanted`: the version this firmware pins; `zip_on_card`: the newest `twatch-sd-*.zip` in the card's root or `null`; `state`: `idle`, `checking`, `downloading`, `unpacking` or `error`; `run` goes up by one each time a check starts |
| `POST /api/desktop/install` | paired | `{source: "auto" \| "card" \| "download"}` → `202 {ok}`, the work goes on in the background. `card`: the newest ZIP on the card; `download`: the pinned ZIP from the release; `auto`: what the watch does by itself. No card: `503 sd_missing` |

## SD card

| Route | Auth | Answer |
|---|---|---|
| `GET /api/sd` | paired | `{present, mounted, fs:"FAT32", card:"SDHC", total, free, error}`. `error` is `null` or a code such as `not_fat32`, `mount_failed`, `io_error` |
| `POST /api/sd/unmount` | paired | `{ok}`, safe to remove. A later insert mounts again. `503 busy`: the watch is using the card right now, for example for music; it stays mounted and is not safe to remove, try again |
| `POST /api/sd/mount` | paired | `{ok}` or `503 sd_missing`, also when the watch is using the bus of the card right now |

Insert, removal, mount and unmount publish `sd.changed` with the same object as `GET /api/sd`.

## Files

Paths are absolute and start with a root: `/sd/...` (SD card) or `/flash/...` (internal FFat). `..` is refused with `400`. A path on a missing card answers `503 sd_missing`.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/files?path=` | paired | → `{path, entries:[{name, dir, size, mtime}]}`, folders first then by name. Missing: `404` |
| `GET /api/files/content?path=` | paired | → the bytes, `Content-Type` from the extension, `Range` supported (`206`). Missing: `404` |
| `PUT /api/files/content?path=` | paired | body = bytes → `{ok, size}`. Creates missing parent folders. Written to `<path>.tmp` then renamed, so a cut never leaves half a file. Publishes `files.changed` |
| `PUT /api/files/content?path=&offset=N` | paired | appends at byte N for resumable uploads: only if the file is exactly N bytes, else `409 conflict` with `size`. Not atomic |
| `POST /api/files/mkdir` | paired | `{path}` → `{ok}`; existing folder is fine |
| `POST /api/files/move` | paired | `{from, to, overwrite?}` → `{ok}`. Existing `to` without `overwrite`: `409` |
| `POST /api/files/copy` | paired | `{from, to, overwrite?}` → `{ok}`. Copies a file or folder (works across `/sd`↔`/flash`). Existing `to` without `overwrite`: `409`; a `to` equal to or inside `from`: `400` |
| `DELETE /api/files?path=` | paired | → `{ok}`. A non-empty folder needs `&recursive=1`, else `409` |

## Tools (P4)

Each tool has its capability; the desktop shows an app only when the watch lists it. Times (`ts`) are UTC epoch seconds from the watch clock.

**The watch UI wins.** A tool used by the app open on the watch (the LoRa app holds the radio, the Recorder the microphone, the NFC app the reader) answers `503 busy` with `"app": "<name>"`. If the watch opens such an app while the desktop uses the tool, the desktop's use stops and its state event says so.

**Polled sensors turn themselves off.** The IMU stream and the GNSS reading run while the desktop asks for them: the first `GET` starts them, and they stop 10 s after the last one.

### Monitor (`monitor`)

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/monitor` | paired | see below |
| `GET /api/logs?after=<n>` | paired | `{lines: [{n, ms, text}], next}`: the last 200 lines the watch logged (web server and tools), only those with `n > after`; fewer when they are long (over 80 bytes on average). A line is at most 255 bytes. `ms` is the watch's uptime; `next` is the `after` for the next call |

```json
{ "uptime_s": 812, "cpu_mhz": 240, "app": "GNSS",
  "battery": { "percent": 76, "charging": false, "mv": 3968, "ma": -85, "temp_c": 27.5, "vbus_mv": 0 },
  "mem": { "heap_free": 182000, "heap_min": 150000, "heap_total": 320000, "psram_free": 6100000, "psram_total": 8388608,
           "heap_internal_free": 40960, "heap_internal_largest": 20480, "psram_static_fallback": 0 },
  "tasks": [ { "name": "loopTask", "stack_free": 16384 } ],
  "workers": { "running": 1, "waiting": 0, "max": 2 },
  "boot": [ { "step": "display", "ms": 812, "free": 143360, "largest": 98304 } ] }
```

`app` is the app open on the watch, `""` on the face or the app list. A value the watch cannot measure is `null`.
`heap_internal_free` and `heap_internal_largest` are the internal RAM left (bytes free, largest free block):
the only RAM the Bluetooth controller, Wi-Fi and task stacks can use, so it decides whether a Bluetooth app
can open. The simulator reports a typical watch's figure.
`psram_static_fallback` is how many bytes of the firmware's large fixed buffers sit in internal RAM because
PSRAM could not take them when the watch started. It is `0` on a healthy watch; anything else means that
much internal RAM is lost to buffers that belong in PSRAM.
`tasks` lists, per running task, the bytes of its stack that were never used.
`workers` counts the tasks that run the desktop's background jobs (scans, recordings, downloads): at most
`max` exist at once, and `waiting` jobs run when one finishes. A job never runs on the HTTP server's own task.
`boot` is the internal RAM left after each step of the watch's start-up (`ms` since power-on), in order, ending
with `ready`: compare two builds step by step to see where one of them lost memory.

### Memory (`memory`)

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/memory` | paired | see below. `503 busy` when the watch has no memory left for the report itself |

```json
{ "uptime_s": 28981, "free": 57344, "largest": 46080,
  "failures": [ { "size": 4096, "caps": 2052, "function": "heap_caps_malloc", "task": "wifi", "app": "BLE Scanner",
                  "uptime_ms": 812345, "free": 31200, "largest": 3800 } ],
  "dropped": 0,
  "apps": [ { "app": "BLE Scanner", "opens": 3, "refusals": 1, "failures": 1, "counted": 2,
              "last_free": -48, "worst_free": -312, "last_largest": 0, "worst_largest": -1024 } ],
  "history": { "every_s": 60, "at_s": [0, 60, 28860, 28920], "free_kb": [55, 57, 40, 41], "largest_kb": [43, 45, 20, 21] } }
```

All figures are internal RAM, in bytes unless the name says otherwise.

- `failures`: the last 16 failed allocations, oldest first. `caps` are the ESP-IDF `MALLOC_CAP_*` bits, `app` is the app
  open then (`""` for none). `free` and `largest` are from when the failure was picked up: up to a second later, or
  only once there was memory again to write it down. Some code tries one kind of memory and then another, so not every
  entry is a fault. `dropped` counts the lost ones: they came too fast, or an app opened or closed
  while there was no memory to write them down. Those in the list are also written to
  `/flash/log/memory-failures.log` (and `memory-failures-previous.log`, 16 KB each, at most 16 lines a minute), which
  survives a restart.
- `apps`: since the watch started, the app with the worst change in `free` first. A change is what was there 15 s after the
  app closed, less what was there before it opened: negative is RAM that did not come back. It is `counted` only when
  nothing else opened in those 15 s and nothing was still settling when the app opened (start-up counts as settling).
- `history`: oldest first, a sample every `every_s` seconds while the watch is awake, the last 1440 (24 waking hours), lost
  on restart. `at_s` is when each was taken, in seconds since the watch started, on a clock that also counts sleep:
  `uptime_s - at_s[i]` is how long ago it was. Two samples further apart than about a minute are a gap in which the watch
  slept. `uptime_ms` of a failure is the same clock, but starts again after 49 days.

When the largest block falls under the 20 KB Bluetooth needs, the watch raises one notification ("Memory is low"), and
again only after it recovered to 24 KB. The notice waits while another message is open or there is no memory to show it,
and is dropped if the block has recovered by then.

### Notifications (`notify`)

| Route | Auth | Body → answer |
|---|---|---|
| `POST /api/notify` | paired | `{id?, title, body?, level?, vibrate?}` → `{ok, id}`. `title` 1–64 bytes, `body` up to 512, `level` `info` (default), `warn` or `alert`, `vibrate` (default true). Shows a pop-up on the watch and wakes its screen; the same `id` (up to 32 bytes) replaces the earlier one. Publishes `notify` |
| `GET /api/notify` | paired | `{items: [{id, title, body, level, ts}]}`, newest first, the last 20 since the watch started |

### Sensors (`sensors.imu`)

| Route | Auth | Answer |
|---|---|---|
| `GET /api/sensors` | paired | `{imu: {roll, pitch, heading, accel: {x, y, z}}, steps, seq}`. Angles in degrees, `accel` in m/s² (`null` until the first sample), `steps` today's count, or `null` when they are not counted, `seq` goes up with each new sample. Poll it (up to 10 times a second) |

### GNSS (`gnss`)

| Route | Auth | Answer |
|---|---|---|
| `GET /api/gnss` | paired | see below |

```json
{ "model": "MIA-M10Q", "fix": true, "lat": 52.2297, "lon": 21.0122, "alt": 112.4, "speed_kmh": 0.4,
  "sats": 9, "time": 1762369200, "ttff_ms": 31000, "antenna": "ok",
  "satellites": [ { "sys": "GPS", "prn": 12, "el": 54, "az": 120, "cn0": 38, "used": true } ] }
```

Without a fix `lat`, `lon`, `alt` and `speed_kmh` are `null`. `time` is the GNSS time or `null`; `antenna` is `ok`, `open`, `short` or `unknown`; `sys` is `GPS`, `GLONASS`, `BeiDou`, `Galileo` or `QZSS`. While the desktop polls it, `gnss.fix` comes once a second. Recorded tracks are GPX files in `/sd/tracks/` (the watch's Track Log app), read through the file API.

### LoRa (`lora`)

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/lora/config` | paired | `{freq, bw, sf, cr, power, sync_word, listen}` |
| `PATCH /api/lora/config` | paired | any subset → the full config, applied to the radio at once. `freq` 150–960 MHz, `bw` one of 7.8, 10.4, 15.6, 20.8, 31.25, 41.7, 62.5, 125, 250, 500 kHz, `sf` 5–12, `cr` 5–8 (4/5–4/8), `power` −9–22 dBm, `sync_word` 0–255, `listen` receive between sends. Out of range: `400`. Kept on the watch's flash |
| `POST /api/lora/send` | paired | `{text}` or `{data_b64}`, 1–255 bytes → `{ok, len}`. Queued and sent in order (up to 8 wait while one is on air; more: `409`); back to receiving afterwards when `listen` is on |
| `GET /api/lora/log` | paired | `{packets: [{n, dir, ts, rssi, snr, len, data_b64}]}`: the last 50 packets sent (`dir: "tx"`, `rssi` and `snr` `null`) and received (`"rx"`), oldest first |

Every route except the log answers `503 busy` while the watch's LoRa Hub, Sub-G, LoRaWAN or Walkie Talkie app is open. When one of the first three opens, the desktop leaves the radio before the app starts; after it has closed, the next request or `listen: true` takes it again. A received packet is published as `lora.rx`.

### NFC (`nfc`)

| Route | Auth | Body → answer |
|---|---|---|
| `POST /api/nfc/scan` | paired | `{seconds?}` 1–60, default 20 → `{ok}`. Turns the reader on; it turns off after that time or `POST /api/nfc/stop`. Publishes `nfc.state` |
| `POST /api/nfc/stop` | paired | → `{ok}` |
| `GET /api/nfc` | paired | `{scanning, last}`. `last` is the last tag read, or `null`: `{uid, type, ts, ndef: [{kind, value}]}`, `uid` hex with colons, `type` the card type the reader reports, `kind` `text`, `uri`, `wifi` (value: the SSID) or `other` |

A tag read while scanning is published as `nfc.tag`. `503 busy` while the watch's NFC, NFC Card or PN532 app is open, or, with the reason as `message`, when the watch's NFC front-end can't be taken. The scan holds the front-end; an NFC app opening on the watch ends it (`nfc.state`), and the chip is powered off when the scan ends.

### Recorder (`recorder`) and player (`audio.play`)

| Route | Auth | Body → answer |
|---|---|---|
| `POST /api/recorder/start` | paired | `{path?, max_s?}` → `{ok, path}`. Records the watch microphone as 16 kHz 16-bit mono WAV straight to the file (default `/sd/data/recordings/rec-YYYYMMDD-HHMMSS.wav`; a given `path` must end in `.wav`), for up to `max_s` (1–600, default 60) seconds. Already recording: `409`. No card: `503 sd_missing`. An app that needs the microphone opened meanwhile: `503 busy`, and no file |
| `POST /api/recorder/stop` | paired | → `{ok, path, duration_ms, size}`. Not recording: `409` |
| `GET /api/recorder` | paired | `{state: "idle"\|"recording", path, elapsed_ms, max_s, level}`, `level` 0–100 |
| `POST /api/audio/play` | paired | `{path}` → `{ok}`: a WAV or MP3 on `/sd` or `/flash`, played on the watch speaker. Missing: `404`; another format: `400` |
| `POST /api/audio/stop` | paired | → `{ok}` |
| `GET /api/audio` | paired | `{playing, path, volume}`, `volume` 0–100 |
| `PATCH /api/audio` | paired | `{volume}` → as `GET` |

The finished recording publishes `files.changed`. The microphone and the speaker have one owner at a time:

| Open on the watch | Start a recording | Play |
|---|---|---|
| Recorder, Walkie Talkie, FM Radio | `503 busy` | `503 busy` |
| Player, Net Radio | `503 busy` | `503 busy` |
| Mic, Music Eyes | `503 busy` | yes |
| I2S Test, NES | yes | `503 busy` |

The other way round, Recorder and Walkie Talkie end a running recording when they open; it is saved, and `recorder` says so. Mic, Music Eyes and FM Radio do not open while one runs: the watch says "Microphone is in use by the web desktop." Every app that uses the speaker stops the music (`audio` with `playing: false`).

### Scanners (`wifi.scan`, `ble.scan`)

A scan runs in the background (the watch's server answers one request at a time, so it never waits for the radio): `POST` starts it, the result comes as an event and stays readable with `GET`.

| Route | Auth | Body → answer |
|---|---|---|
| `POST /api/wifi/scan` | paired | → `202 {ok}`. A scan takes about 3–7 s, at most 15 s; the watch stays on its network, but may answer other requests only after the scan. A scan already running is joined. `503 busy` with `app` while the open app has paused the background scans, as WiFi and WiFi Analyzer do; that also ends a running scan, and the last result stays. The same holds for `POST /api/ble/scan`, `GET /api/net/channels`, `POST /api/deauthflood/scan` and `POST /api/wardrive/scan`; Sentinel leaves out its scans |
| `GET /api/wifi/scan` | paired | `{scanning, outcome, ts, networks: [{ssid, bssid, rssi, channel, auth}]}`: the last complete scan, strongest first, `ts` `null` before it. `outcome` is how the last scan ended: `complete` (`networks` may be empty: nothing was found), `failed` (it could not start, the driver cut it off, or it did not end within 15 s), `stopped` (by an app on the watch), or `null` before the first end. After `failed` and `stopped`, `ts` and `networks` are still those of the scan before. `auth`: `open`, `wep`, `wpa`, `wpa2`, `wpa/wpa2`, `wpa2-ent`, `wpa3`, `wpa2/wpa3` or `other` |
| `POST /api/ble/scan` | paired | `{seconds?}` 1–15, default 5 → `202 {ok}`. `503 busy` with `app` while the watch's BLE Scan or BLE HID app is open, or an app that has paused the background scans |
| `GET /api/ble/scan` | paired | `{scanning, outcome, ts, devices: [{addr, name, rssi, connectable, mfr, services}]}`: the last complete scan, strongest first, `ts` `null` before it. `outcome` is how the last scan ended: `complete` (`devices` may be empty: nothing was heard), `failed` (it could not start, was interrupted, or the watch had no memory), `stopped` (by an app on the watch), or `null` before the first end. After `failed` and `stopped`, `ts` and `devices` are still those of the scan before. `name` and `mfr` (manufacturer data, hex) may be `""`; `services` is a list of UUIDs. `503 busy` when the watch has no memory for the answer |

When a scan ends, `wifi.scan` or `ble.scan` carries the same object as the `GET`. Without memory for it, `ble.scan` is left out: a client that waits for it asks with `GET`.

## Tools wave 2 (P5)

The same rules as P4: one capability per tool, `503 busy` with `"app"` while the matching watch app is open. These reach hardware the simulator cannot fully stand in for (USB, ESP-NOW, a second watch, the flash), so the simulator fakes them (Test hooks) and they are first proven on a real watch.

### Link: ESP-NOW file transfer (`link.espnow`)

Send a file to another T-Watch over ESP-NOW, with no Wi-Fi network between them. Watches running this announce themselves; the desktop lists the ones in range and sends a file to one.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/link` | paired | `{enabled, mac, name, peers: [{mac, name, rssi, last_seen}], transfer}`. `transfer` is `null` or the one in flight (below) |
| `POST /api/link/enable` | paired | `{on}` → `{ok, enabled}`. Turns ESP-NOW and the 2 s "hello" announcement on or off. Off by default |
| `POST /api/link/send` | paired | `{path, to_mac}` → `202 {ok}`. Sends a file on `/sd` or `/flash` to a peer's MAC (`"ff:ff:ff:ff:ff:ff"` broadcasts to every watch in range). One transfer at a time: a second → `409`. A missing peer → `404`. No card → `503 sd_missing` |
| `POST /api/link/cancel` | paired | → `{ok}`. Stops the transfer in flight |

A transfer: `{dir: "tx"|"rx", peer, name, size, done, state: "sending"|"receiving"|"done"|"error", error}`. Received files are written to `/sd/data/link/<name>` (a clash gets ` (2)` and so on). Chunks are sent stop-and-wait with a CRC and retries; a lost peer ends the transfer with `error`. Events: `link` on every state, peer-list and progress change, and `files.changed` when a file arrives.

### USB HID: keyboard scripts (`usb.hid`)

The watch is a USB keyboard to the computer it is plugged into. It types text and runs DuckyScript — the same subset the watch's BadUSB app runs. For the computer it is plugged into, with permission: a convenience for setup and testing, not for use against machines that are not yours.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/hid` | paired | `{available, state: "idle"|"armed"|"running", script, line, lines}`. `available` is false until the USB cable is in and the host enumerates the keyboard |
| `POST /api/hid/type` | paired | `{text}` 1–1024 chars → `{ok}`. Types it once, now. `503 hid_unavailable` when no host |
| `POST /api/hid/run` | paired | `{path}` (a `.txt`/`.duck`/`.ducky` on `/sd`) or `{text}` (the script itself, up to 16 KB) → `202 {ok}`. Arms for 2 s, then runs. Already running → `409` |
| `POST /api/hid/stop` | paired | → `{ok}`. Stops the running script |

DuckyScript subset: `STRING`, `DELAY ms`, `DEFAULT_DELAY ms`, `ENTER`/`TAB`/`ESC`/`GUI`/arrows and the function keys, and modifier combos such as `CTRL ALT DEL` or `GUI r`. Scripts are ordinary files, edited through the file API; the desktop keeps them in `/sd/data/badusb/`. Events: `hid` on each state or line change. `503 busy` while the watch's BadUSB app is open.

### Wi-Fi tools (`wifi.tools`)

The watch's own network diagnostics and RF overview — the Network Tools and Wi-Fi Analyzer apps, from the browser. Read-only: it looks at the air and reaches out from the watch; it does not transmit management frames or attack anything.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/net` | paired | `{connected, ssid, ip, gateway, netmask, dns, rssi, channel, mac}` for the watch's own connection |
| `POST /api/net/resolve` | paired | `{host}` → `{ok, ip, ms}`; a failure is `{ok:false, ms}`. Needs Wi-Fi: `409 offline` |
| `POST /api/net/tcp` | paired | `{host, port}` (port 1–65535) → `{ok, ms}` or `{ok:false, ms}`: can a TCP connection be opened. `409 offline` |
| `GET /api/net/channels` | paired | the 2.4 GHz RF overview from a scan: `{best, scanning, outcome, channels: [{channel, count, score}], aps: [{ssid, bssid, channel, rssi}]}`, `best` the least-busy channel to use. The request starts a scan when the last one ended more than 20 s ago or there was none, and answers at once with what the last complete one found: ask again while `scanning` is `true`. `outcome` as in `GET /api/wifi/scan` |

`503 busy` while the watch's Network Tools or Wi-Fi Analyzer app is open.

### Firmware update (`ota`)

Replace the firmware over the air, into the spare app slot. The one that ran until then stays in the other slot, for `rollback`; the watch goes back to it by itself only when the new build does not get as far as its own code. **Irreversible-ish and able to brick the watch: the desktop confirms twice and checks the file before it starts.**

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/ota` | paired | `{slot, other_slot, state: "idle"|"writing"|"ready"|"error", progress:{done,total}, error, can_rollback}`. `slot` the running partition (`"app0"`/`"app1"`), `can_rollback` whether the other slot holds a build that has worked: `false` from the start of an upload on, also after a restart, until a commit. `error` is a text or `null`; with `idle` or `ready` it says why the last step was refused |
| `POST /api/ota/upload` | paired | body = the firmware `.bin` (raw bytes, `Content-Length` required) → `{ok, size}`. Streams into the spare slot and verifies the image; a file that is no firmware image or is too large → `400 bad_image`/`413 too_large` and the slot is left untouched; one that is cut short or does not verify → `400 bad_image` (`state` `error`), and what the slot held is lost. `500 internal` when the flash refuses, `503 busy` while another upload runs, or when the watch's UI does not answer for 3 s; in the middle of an upload `state` is then `error`, and the image has to be sent again. The watch goes on starting the slot it runs, also after a restart, until `commit`. Publishes `ota` as it writes |
| `POST /api/ota/commit` | paired | chooses the new slot → `{ok}`, then the watch reboots into it after about a second. Only after a good upload, else `409`. When the slot cannot be chosen → `500 internal` with the reason in `message`, no reboot, and `state` stays `ready`. `503 busy` when the watch's UI does not answer for 3 s: nothing is changed, try again |
| `POST /api/ota/rollback` | paired | → `{ok}`, reboots into the other slot. `409` when `can_rollback` is `false`; `500 internal` and `503 busy` as for `commit` |

The new build counts as good before its `setup()` runs. One that crashes or hangs later is not rolled back: `rollback` needs it to run well enough to answer, and otherwise only a flash over USB helps (`next-step-ota-rollback.md`). Events: `ota` on each state and progress change.

### TOTP authenticator (`totp`)

Time-based one-time codes (RFC 6238 / RFC 4226, HMAC-SHA1). Secrets live on the watch (`/sd/totp/accounts.tsv`) and codes are computed on the watch from its own clock, so a shared secret never has to leave the device to be useful; the desktop and the on-device app only display the codes. Self-contained crypto (a small SHA-1 + HMAC-SHA1 and a Base32 decoder) keeps the firmware and the simulator byte-identical with no platform crypto dependency. v1 is HMAC-SHA1 only. `otpauth://` URIs are parsed in the browser into these fields.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/totp` | paired | `{epoch, accounts:[{id, issuer, account, digits, period, code, remaining_s}]}` — the current code for each stored account; the secret is never returned. `?at=<epoch>` computes at a given time (for testing against RFC vectors) |
| `POST /api/totp/add` | paired | `{issuer?, account?, secret, digits?, period?}` → `{ok, id}`. `secret` is Base32 (spaces/dashes/case ignored); `digits` 6–8 (default 6), `period` 10–120 s (default 30). At least one of `issuer`/`account` is required. Bad Base32 → `400 bad_secret`; too many accounts → `409 full` |
| `POST /api/totp/delete` | paired | `{id, issuer?, account?}` → `{ok}`. `404` if the id is out of range. An id is only the place in the list: with `issuer` or `account`, `409 conflict` if the account there has another one, and nothing is removed. Adding and deleting also answer `409 conflict` while the file has a line that is no account, or more than 50 accounts |
| `POST /api/totp/preview` | paired | `{secret, at?, digits?, period?}` → `{code, remaining_s}` without storing anything — used by the add form to confirm a secret produces the code the user's other app shows |

### Wardrive → WiGLE CSV (`wardrive`)

Catalogues the Wi-Fi access points around the watch across repeated scans and tags each with the GNSS fix at the moment of the strongest signal, then exports the catalogue as a [WiGLE](https://wigle.net) 1.6 CSV for upload. The Wi-Fi scan is an active one: the watch sends probe requests. Access points are deduped by BSSID (the strongest heard signal wins the recorded position; the sighting `count`, `first_seen` and `last_seen` are kept). The browser sets the scan cadence (it drives `POST /api/wardrive/scan` on a timer); the watch runs each scan and keeps the catalogue. The capability is present only on boards with GNSS. Up to 512 access points are kept per session; `GET` returns up to 400 of them (`truncated: true` past that), and export always writes them all. Networks without a GPS fix are kept in the session but left out of the CSV (reported as `skipped`).

| Route | Auth | Notes |
|---|---|---|
| `GET /api/wardrive` | paired | `{running, scanning, started, ts, count, with_fix, networks:[{ssid, bssid, auth, channel, rssi, count, first_seen, last_seen, has_fix, lat?, lon?, alt?}]}` — the session state and catalogue, `rssi` the strongest heard. `lat`/`lon`/`alt` are present only when `has_fix` |
| `POST /api/wardrive/start` | paired | Begin a session: clears the catalogue and starts recording → the status |
| `POST /api/wardrive/stop` | paired | Stop recording (the catalogue is kept) → the status |
| `POST /api/wardrive/scan` | paired | `→ 202 {ok}`. Runs one Wi-Fi scan and merges the results with the current GNSS fix; publishes `wardrive` when it ends. A scan that an app ends by pausing the background scans changes nothing, `ts` neither. `409 not_running` if no session is active, and a scan already running is ignored |
| `POST /api/wardrive/clear` | paired | Drop the catalogue (keeps the session running) → the status. `409 busy` while a scan is in flight |
| `POST /api/wardrive/export` | paired | `{path?}` → `{ok, path, rows, skipped}`. Writes a WiGLE-1.6 CSV (a `WigleWifi-1.6,…` pre-header, then `MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,AltitudeMeters,AccuracyMeters,Type`). `path` must be under `/sd` or `/flash`; the default is `/sd/wardrive/wardrive-<timestamp>.csv`. Only networks with a fix are written; `skipped` counts the rest |

### Assistant (`assistant`) — later

Voice to the watch, an answer spoken back: record on the watch (`recorder`), the browser does speech-to-text, the language model and text-to-speech, the reply plays on the watch (`audio.play`). It needs a model endpoint and a key, so it waits until the desktop has a settings place for those. No firmware routes of its own; it is built on the P4 recorder and player.

## Tools wave 3: P9 NucleoOS parity

### Wi-Fi sniffer (`wifi.sniffer`)

Passive promiscuous Wi-Fi capture, writing 802.11 frames to a `.pcap` file on the SD card. The resulting file can be opened in Wireshark or any pcap-aware tool. The watch never transmits while sniffing.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/sniffer` | paired | `{active, channel, filter, packets, drops, bytes, seen, management, control, data, beacons, probes, deauth, eapol, handshakes, aps: [{bssid, ssid, channel, rssi, beacons}], file, error}`. `channel` is `-1` (all), `1-13`, or `null`. `seen` counts observed frames before filtering; `packets` counts frames saved to the PCAP. `handshakes` counts complete WPA/WPA2 four-way handshakes inferred from EAPOL-Key messages |
| `POST /api/sniffer/start` | paired | `{channel?, filter?, max_bytes?, path?}` → `{ok}`. `channel` -1 (all, default), 1-13; `filter` `all` (default), `management`, `data`, `beacons`, `probes` or `eapol` filters what is written to the PCAP (frame counters and the AP list still observe every frame); `max_bytes` 0 (unlimited, default); `path` to the .pcap file, default `/sd/data/sniffer/capture-<timestamp>.pcap` |
| `POST /api/sniffer/stop` | paired | → `{ok}` |

When the capture fills `max_bytes` it stops automatically and publishes a `sniffer` event with `{active:false, reason:"max_bytes"}`. A path on a missing card answers `503 sd_missing`.

### Airspace (`airspace`)

Wi-Fi attack detection from passive capture. The blue-team counterpart of the offensive Wi-Fi tools — it listens for deauth floods, broadcast deauth, evil-twin APs and beacon floods, and publishes alerts when it detects them. Fully passive, never transmits.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/airspace` | paired | `{active, deauth_total, deauth_floods, beacon_total, beacon_floods, evil_twins, started}` |
| `POST /api/airspace/start` | paired | → `{ok}`. Starts passive monitoring |
| `POST /api/airspace/stop` | paired | → `{ok}` |

Alerts are published as `airspace` events: `{type:"deauth_flood"|"beacon_flood"|"evil_twin", detail, bssid, rssi}`. `503 busy` while the watch's WiFi Sniffer app is open (they share the promiscuous mode).

### Sentinel (`sentinel`)

BLE anti-stalking: a passive scan that flags BLE devices appearing persistently across multiple scan cycles in different locations. Fully passive, never transmits.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/sentinel` | paired | `{active, started, device_count, devices: [{addr, name, rssi, first_seen, last_seen, sightings, stalking}]}` |
| `POST /api/sentinel/start` | paired | → `{ok}`. Starts monitoring |
| `POST /api/sentinel/stop` | paired | → `{ok}` |

A device flagged as stalking triggers a `sentinel` event: `{type:"stalking", addr, name, rssi, sightings}`. Devices older than 1 hour are automatically forgotten.

### Wi-Fi CSI presence and nearby peers (`presence.csi`, `presence.faro`, `presence.alarm`, `presence.history`, `presence.peers`)

Wi-Fi CSI estimates human motion from changes in the normalized subcarrier amplitude profile of frames received from the connected 2.4 GHz access point. It does not identify or count people and does not provide a location. Keep the watch and AP fixed and calibrate while the room is empty and still. Presence is latched for 10 seconds after the latest detected motion. Hardware accuracy, environmental suitability and reconnect behaviour still require on-watch validation.

While sensing, the watch disables modem sleep, restores the previous power-save mode on stop, and sends an ICMP echo request to its own gateway up to 20 times/second to maintain CSI traffic. Sensing does not inject raw 802.11 frames. Sniffer, Airspace and the other radio-owned tools must be stopped first.

An optional second watch in **Faro transmitter** mode broadcasts an 8-byte `TWF1` + counter ESP-NOW payload every 10 ms (100 Hz). Both devices must use the same 2.4 GHz channel. The receiver discovers the Faro source MAC from its action frames and runs a second independent detector. A Faro link is absent after 3 seconds without frames. Faro mode transmits instead of sensing; its `sent` counter means accepted by ESP-NOW, not confirmed over the air.

The intrusion alarm follows `off → arming → armed → triggered`. It requires a calibrated router zone, waits the configured exit delay plus a 1.5-second settling grace, and triggers only on live motion in either linked zone—not on the 10-second presence hold. It beeps/vibrates on the watch and automatically returns to `off` after the siren duration. Manual disarm works in every active state; stopping CSI also disarms. Exit/duration settings persist in internal flash; alarm state, trigger counters and graph history are runtime-only.

`csi.zones` contains independent `router` and `faro` objects with `{id, linked, state, calibrating, present, motion, score, level, noise, threshold, samples, rate, drops, rssi, channel, last_motion_ms}`. Faro adds `{discovered, last_seen_ms, mac}` and states `waiting`/`absent`. `csi.history` is newest-last, capped at 120 × 500 ms buckets (60 seconds): `{t, router, faro}`, with scores 0–100. It is deliberately not persisted, so reboot cannot revive stale motion.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/presence` | paired | Peer fields below plus `csi` (original fields, `zones`, `history`), `faro: {active, channel, mac, sent, rate, tx_errors, started, error}`, and `alarm: {state, remaining_s, exit_s, duration_s, triggers, zone, error}` |
| `POST /api/presence/csi/start` | paired | `{threshold?:0.05-0.95}` → `{ok}`. Default 0.35. Starts calibration; at least 32 valid CSI frames are required |
| `POST /api/presence/csi/stop` | paired | → `{ok}`. Disables CSI/promiscuous mode, restores Wi-Fi power save and disarms the alarm |
| `POST /api/presence/csi/calibrate` | paired | `{zone?:"router"\|"faro"\|"all"}` → `{ok}`. Default `all`; Faro-only calibration requires a live link |
| `POST /api/presence/faro/start` | paired | `{channel?:1-13}` → `{ok}`. Starts the 100 Hz transmitter. Defaults to the connected AP channel, or channel 1 when disconnected; a different connected-channel request fails |
| `POST /api/presence/faro/stop` | paired | → `{ok}`. Stops the timer/ESP-NOW transmission and restores power save |
| `POST /api/presence/alarm/arm` | paired | `{exit_s?:5-120, duration_s?:10-300}` → `{ok}`. Defaults to saved settings. Requires active, calibrated router sensing |
| `POST /api/presence/alarm/disarm` | paired | → `{ok}`. Disarms `arming`, `armed` or `triggered` state |
| `POST /api/presence/start` | paired | → `{ok}`. Starts separate ESP-NOW peer discovery |
| `POST /api/presence/stop` | paired | → `{ok}`. Stops peer discovery only |

CSI `state` is `stopped`, `calibrating`, `clear`, `motion` or `present`. `score` is normalized 0–1, `rate` is accepted frames in the last second, `drops` counts raw samples lost when the analysis queue was full, and `last_motion_ms` is device uptime, not UTC. Start can return `503 busy`, `503 wifi_required` or `503 csi_unavailable` with a readable `message`.

`presence.csi` events report `{event:"calibrated"|"motion"|"still"|"present"|"clear"|"faro_found"|"faro_lost", zone:"router"|"faro", state, present, motion, score}` on transitions. `presence.alarm` reports `{event:"arming"|"armed"|"triggered"|"disarmed"|"timeout"|"sensing_stopped", state, remaining_s, triggers, zone}`. `presence.faro` reports transmitter `{active}` on start/stop.

The original peer fields are `{active, started, peers_ever, peers: [{mac, name, rssi, first_seen, last_seen, present}], history: [{ts, mac, name, event}], error}`. Peer `event` is `"appeared"` or `"disappeared"`. Peers not seen for 5 minutes are marked as gone. A separate `presence` event is published on arrival and departure and includes `event`, `mac`, `name` and `rssi`.

### FIDO2 security key (`fido2`, simulator + opt-in USB transport)

**The default `twatch_ultra` firmware still does not expose a CTAP/FIDO transport: it does not advertise this capability and returns `503 fido_unavailable` for mutations.** A real CTAP2/CTAPHID authenticator core exists (`fido2_core.cpp`: GetInfo, MakeCredential, GetAssertion, CredentialManagement, ClientPIN pinProtocol 1, Reset; ES256; host conformance `tools/run_fido2_host_test.sh` 41/41). On the **simulator the routes below are backed by that core** (build with OpenSSL, auto-detected by the emulator), so credentials are real ES256 keys stored under the simulator's internal flash (`sim_flash/fido2/`); the JS mock keeps its in-memory fake with the same contract.

The opt-in `twatch_ultra_fido` build adds the device side: TinyUSB CTAPHID HID (`src/usb/USB_FIDO.cpp`), credentials in `<FFat>/fido2/fido2.dat`, and BOOT-button user presence (`fido2_device.cpp`). In that build the routes below and a browser drive the same core. It has only been compile-validated: real-browser registration/assertion, PIN flows and the approve prompt are still hardware gates, so the default build keeps hiding the capability.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/fido2` | paired | `{available, state, credentials, error}` |
| `POST /api/fido2/register` | paired | `{rp, user}` → `{ok}`. Register a new credential |
| `POST /api/fido2/authenticate` | paired | `{rp}` → `{ok}`. Authenticate with an existing credential. `404 not_found` when no credential exists for this RP |
| `GET /api/fido2/credentials` | paired | `{credentials: [{index, rp, user}]}` |
| `POST /api/fido2/remove` | paired | `{index}` → `{ok}` |

`503 hid_unavailable` when the USB HID is not enumerated by a host.

### Evil portal (`evil.portal`)

Rogue AP + captive portal for credential harvesting. Security audit tool — only for testing networks you own or have explicit permission to test. Every start, clone and probe-discovery request requires `authorized:true`. Closing the native watch page or stopping the web server stops the AP/scan/clone and restores the saved Wi-Fi station configuration before requesting reconnect.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/evilportal` | paired | `{active, mode, ssid, clients, attempts, started, templates, templateError, karmaScanning, cloning, cloneName, cloneSsid, cloneBytes, settings, error}`. `mode`: `0` standalone, `1` twin (`coherent` distinguishes WPA2 from open), `2` KARMA core. Templates have `{id, name, builtin, source?}`; custom IDs start at 100 |
| `POST /api/evilportal/start` | paired | `{ssid?, templateId?, gateway?, authorized:true}` → `{ok, ssid}`. Starts a standalone open AP; default SSID `Free Wi-Fi` |
| `POST /api/evilportal/start-twin` | paired | `{ssid, bssid, channel?, coherent, psk?, templateId?, gateway?, authorized:true}` → `{ok, ssid}`. `coherent:false` starts an open twin. `coherent:true` starts WPA2 and requires the operator-known lab AP `psk` (8–63 printable ASCII bytes); no security downgrade |
| `POST /api/evilportal/templates/reload` | paired | `{...}` → `{ok, count, rejected}`. Rescans custom SD templates. Invalid files are omitted, never served |
| `POST /api/evilportal/karma-scan` | paired | `{seconds?:1-120, authorized:true}` → `202 {ok, scanning, seconds}`. Passively hops channels 1–13 and collects directed probe requests; no frames are injected |
| `GET /api/evilportal/karma` | paired | `{scanning, probes:[{ssid, hits, clients, rssi, channel, last_seen, lastClient}]}`. Hits aggregate by SSID; `clients` counts unique source MACs retained for that SSID |
| `POST /api/evilportal/start-karma` | paired | `{ssid?, templateId?, gateway?, channel?, authorized:true}` → `{ok, mode:"karma", ssid}`. Opens an AP using the selected or most-seen discovered SSID. This is KARMA core, not dynamic per-probe response |
| `POST /api/evilportal/clone` | paired | `{ssid, authorized:true}` → `202 {ok, cloning, ssid}`. Joins an authorized open lab AP, fetches its captive page and atomically saves `cloned.html` after validation. Poll the main status route; stop cancels |
| `PUT /api/evilportal/settings` | paired | `{pwdMode?, verify?, gateway?, autoStopBase?, autoStopExtended?, debug?}` → `{ok}`. `verify:true` queues twin-capture PSK checks against the selected BSSID |
| `POST /api/evilportal/stop` | paired | → `{ok}`. Stops the AP/DNS server, probe scan or page clone |
| `GET /api/evilportal/captures` | paired | `{captures: [{mac, hostname, url, username, password, verification, ts}]}`. Password output follows the redaction setting; hidden by default. `verification`: `off`, `queued`, `checking`, `valid`, `invalid` or `error` |
| `POST /api/evilportal/clear` | paired | → `{ok}`. Clears captures after explicit desktop/native confirmation |

Custom templates persist as `.html` files under **`/sd/data/evilportal/portals/`**. Filenames are limited to 6–64 safe ASCII characters (letters, digits, `.`, `_`, `-`), with no `..`; maximum content size is 64 KiB. A template must be self-contained HTML with a `POST /login` form and `username`/`password` fields. Scripts, iframes/objects, external resources and malformed HTML fail closed. Upload through the Files API or the Evil Portal app, then reload the catalog. Files remain available after reboot while the card is present.

Live cloning uses the Android connectivity-check URL over plain HTTP and follows redirects. A `204` means no captive page. The response is capped at 64 KiB and must already pass the same safe-template rules; arbitrary active pages are rejected rather than executed or sanitized heuristically. A successful clone replaces `cloned.html` through a temporary file and immediately reloads the catalog. On hardware, PSK verification tries one captured password at a time against only the requested twin BSSID/channel, with a 10-second timeout, then restores the station configuration saved before the test. These radio flows still require authorized-lab validation on the watch.

Whilst the portal is active, non-API HTTP requests from connected clients are intercepted before static routing and served the selected portal. API routes remain authenticated. DNS resolves every domain to the watch's IP.

### Deauth flood (`deauth.flood`)

802.11 deauthentication frame injection to disconnect devices from a target network. Security audit tool — only for testing networks you own or have explicit permission to test. Injects deauth frames at a configurable rate against a specific BSSID and optional station.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/deauthflood` | paired | `{active, targetBssid, targetStation, targetSsid, channel, sent, txErrors, ratePps, started, reconnect, campaign, progress, error}`. Aggregate accepted/failed counters equal the sums in `progress` during campaigns |
| `POST /api/deauthflood/start` | paired | `{bssid, station?, channel?, rate?, authorized:true}` → `{ok}`. `station` defaults to broadcast (`ff:ff:ff:ff:ff:ff`), `channel` 1-13, `rate` 1-100 pkts/s (default 10). Explicit authorization is required |
| `POST /api/deauthflood/campaign/start` | paired | `{targets:[bssid...], station?, frames:1-100000, rate:1-100, authorized:true}` → `{ok, active}`. Select 1-8 unique BSSIDs from the latest scan. Runs targets sequentially and independently to the accepted-frame goal; 25 consecutive injection failures skip a target. Unsupported channels become per-target errors without blocking others |
| `POST /api/deauthflood/stop` | paired | → `{ok}`. Also stops a campaign; `/campaign/stop` is an alias |

Requires the Wi-Fi interface to disconnect from any network during the flood.

Campaign `progress` entries contain `{ssid, bssid, station, channel, auth, state, accepted, failed, goal, elapsedMs, pmfLimited, error}`. States are `pending`, `running`, `done`, `error` and `pmf_limited`. WPA3 or WPA2/WPA3 targets finish as `pmf_limited`: radio acceptance is measured, but PMF-protected clients may ignore the frames and no disconnection is claimed. `reconnect` is `{pending, reconnected, attempts, elapsedMs}`; hardware retries up to three times over 20 seconds and reports failure as `reconnected:false`, never fake success.

### Beacon spam (`beacon.spam`)

Fake SSID beacon flooding. Security audit tool — only for use in controlled environments you own. Injects fake 802.11 beacon frames with sequentially named SSIDs into the airspace.

| Route | Auth | Body → answer |
|---|---|---|
| `GET /api/beaconspam` | paired | `{active, channel, beacons, txErrors, ssids, prefix, started, reconnect, campaign, progress, customSsids, error}` |
| `POST /api/beaconspam/start` | paired | `{prefix?, count?, channel?, mode?, authorized:true}` → `{ok}`. `prefix` (default "FreeNet"), `count` of unique SSIDs (default 20), `channel` 0 (hop) or 1-13, `mode` `generated` or `custom`. Explicit authorization is required |
| `POST /api/beaconspam/campaign/start` | paired | `{mode, prefix?, count?:1-64, channel?, framesPerSsid:1-10000, authorized:true}` → `{ok, active}`. Runs each generated/custom SSID to its accepted-frame goal, then stops. Maximum 64 SSIDs; 25 consecutive failures skip only the current SSID |
| `POST /api/beaconspam/stop` | paired | → `{ok}`. Also stops a campaign; `/campaign/stop` is an alias |
| `PUT /api/beaconspam/ssids` | paired | JSON array of up to 64 SSIDs, each 1-32 UTF-8 bytes → `{ok, count}` |

Beacon campaign `progress` entries contain `{ssid, state, accepted, failed, goal, elapsedMs, error}` with states `pending`, `running`, `done` and `error`. `campaign` reports `{active, current, completed, count, framesPerSsid}`. Reconnect telemetry has the same contract as Deauth Flood. Accepted counters count frames accepted by the radio driver, not independently observed on-air frames; real-lab acceptance still requires packet captures.

## Events

`GET /api/events` upgrades to a WebSocket (paired only).

- Every message from the watch: `{"t":"<topic>","seq":<n>,"d":{...}}`, `seq` +1 per message.
- First message: `{"t":"hello","seq":0,"d":{"api":1,"caps":[...]}}`.
- **One desktop at a time:** a new connection sends `{"t":"seat.lost"}` to the previous one and closes it.
- Messages from the browser are ignored in v1.
- **A browser that does not read** (a computer that sleeps) keeps the watch's server waiting, by the code for 20 to 30 s
  (each part of an event may take 10 s; 14.8 s were measured with the same server on a Mac, none on a watch). The watch
  then closes the connection, and the page connects again by itself, normally after 1 s. Up to 16 events wait
  meanwhile, later ones are dropped.
- **When the connection drops** the page connects again by itself: after 1 s, then 2, 4 and so on up to 32 s, with a
  banner once it has been gone for 3 s. After `system.wifi.pausing` or `system.desktop.pausing` it closes the connection
  itself, because a watch without Wi-Fi cannot do it any more, and says at once which app is open. Until the watch
  answers it then tries every 4 s at the latest, and gives up each try after 2 s.

| Topic | `d` | Phase |
|---|---|---|
| `battery` | `{percent, charging, mv}`, on change | P1 |
| `sd.changed` | as `GET /api/sd` | P1 |
| `files.changed` | `{op:"write"\|"mkdir"\|"move"\|"delete", path, to?}` | P1 |
| `settings.changed` | the full settings | P1 |
| `net` | `{mode, ssid, ip, rssi}` | P1 |
| `theme` | as `device.theme`, when the watch's colour preset changes | P3 |
| `desktop` | as `GET /api/desktop`, on each state change and about 3 times a second while it downloads or unpacks | P3 |
| `notify` | `{id, title, body, level, ts}`, each notification shown on the watch | P4 |
| `lora.rx` | a received packet, as in `GET /api/lora/log` | P4 |
| `gnss.fix` | `{fix, lat, lon, alt, speed_kmh, sats, time}`, once a second while the desktop watches the GNSS | P4 |
| `nfc.tag` | a tag, as `GET /api/nfc` `last` | P4 |
| `nfc.state` | `{scanning}`, when the reader starts or stops | P4 |
| `recorder` | as `GET /api/recorder`, on start and stop and 4 times a second while recording | P4 |
| `audio` | as `GET /api/audio`, on change | P4 |
| `wifi.scan`, `ble.scan` | as `GET /api/wifi/scan` and `GET /api/ble/scan`, when a scan ends | P4 |
| `wardrive` | the wardrive status (counts, no network list), when a scan ends | P9 |
| `link` | as `GET /api/link`, on peer, state and transfer changes | P5 |
| `hid` | as `GET /api/hid`, on state or line changes | P5 |
| `ota` | as `GET /api/ota`, while writing and on state changes | P5 |
| `sniffer` | `{active, reason?}`, capture state changes | P9 |
| `airspace` | `{type, detail, bssid, rssi}`, alerts for detected attacks | P9 |
| `sentinel` | `{type:"stalking", addr, name, rssi, sightings}`, a device flagged | P9 |
| `presence` | ESP-NOW peer arrival/departure | P9 |
| `presence.csi` | CSI calibration, per-zone motion/presence and Faro link transitions | P9/P9.5 |
| `presence.alarm` | Arming, armed, triggered, disarm and timeout transitions | P9.5 |
| `presence.faro` | Faro transmitter start/stop | P9.5 |
| `system.wifi.pausing` | `{by, app}`, e.g. `{"by":"Bluetooth","app":"BLE Scanner"}`: a Bluetooth watch app opened, so the watch turns Wi-Fi off. `by` is `the open app` when the app itself asks for Wi-Fi to be off. Sent just before the link goes down; the desktop reconnects (no PIN) when the app closes. A request that does not end can still stop the pause after this event: then the connection stays and the app does not open | lifecycle |
| `system.desktop.pausing` | `{app}`, e.g. `{"app":"Sample"}`: a watch app opened that needs the web desktop off the network. Wi-Fi stays on. Otherwise as `system.wifi.pausing`. No app of today asks for it | lifecycle |

## Static files

- `/rescue`: the rescue page built into the firmware (pairing, SD status, desktop install). Always available.
- `/` and `/<asset>`: `/sd/web/<asset>` if `/sd/web/manifest.json` exists and its `api` is `1`; otherwise `/` is the rescue page and other paths are `404`.
- `/apps/<id>/<rest>`: `/sd/web/apps/<id>/<rest>`.
- A `<file>.gz` twin is sent with `Content-Encoding: gzip`. `ETag` + `304`. HTML adds `X-Frame-Options: SAMEORIGIN`.

## Capabilities

| Cap | Routes | Phase |
|---|---|---|
| `files`, `sd`, `settings`, `time` | as above | P1 |
| `files.flash` | `/flash/...` paths | P1 |
| `screen` | `GET /api/screen` | P3 |
| `input` | `POST /api/input` | P3 |
| `display` | `POST /api/display` | P3 |
| `monitor` | `GET /api/monitor`, `GET /api/logs` | P4 |
| `memory` | `GET /api/memory` | — |
| `notify` | `POST /api/notify`, `GET /api/notify`, events `notify` | P4 |
| `sensors.imu` | `GET /api/sensors` | P4 |
| `gnss` | `GET /api/gnss`, events `gnss.fix` | P4 |
| `lora` | `GET/PATCH /api/lora/config`, `POST /api/lora/send`, `GET /api/lora/log`, events `lora.rx` | P4 |
| `nfc` | `POST /api/nfc/scan\|stop`, `GET /api/nfc`, events `nfc.tag`, `nfc.state` | P4 |
| `recorder` | `POST /api/recorder/start\|stop`, `GET /api/recorder`, events `recorder` | P4 |
| `audio.play` | `POST /api/audio/play\|stop`, `GET/PATCH /api/audio`, events `audio` | P4 |
| `wifi.scan` | `POST/GET /api/wifi/scan`, events `wifi.scan` | P4 |
| `ble.scan` | `POST/GET /api/ble/scan`, events `ble.scan` | P4 |
| `wardrive` | `GET /api/wardrive`, `POST /api/wardrive/start\|stop\|scan\|clear\|export`, events `wardrive`; GNSS boards only | P9 |
| `ir` | infrared send and learn: reserved, the T-Watch Ultra has no IR hardware | — |
| `wifi.manage` | saved Wi-Fi networks: later | — |
| `desktop.install` | `GET /api/desktop`, `POST /api/desktop/install` | P3 |
| `link.espnow` | `GET /api/link`, `POST /api/link/enable\|send\|cancel`, events `link` | P5 |
| `usb.hid` | `GET /api/hid`, `POST /api/hid/type\|run\|stop`, events `hid` | P5 |
| `wifi.tools` | `GET /api/net`, `POST /api/net/resolve\|tcp`, `GET /api/net/channels` | P5 |
| `ota` | `GET /api/ota`, `POST /api/ota/upload|commit|rollback`, events `ota` | P5 |
| `assistant` | no routes of its own: the P4 recorder and player | later |
| `wifi.sniffer` | `GET /api/sniffer`, `POST /api/sniffer/start|stop`, events `sniffer` | P9 |
| `airspace` | `GET /api/airspace`, `POST /api/airspace/start|stop`, events `airspace` | P9 |
| `sentinel` | `GET /api/sentinel`, `POST /api/sentinel/start|stop`, events `sentinel` | P9 |
| `presence.peers` | `GET /api/presence`, `POST /api/presence/start|stop`, events `presence` | P9 |
| `presence.csi` | `GET /api/presence`, `POST /api/presence/csi/start|stop|calibrate`, events `presence.csi` | P9 |
| `presence.faro` | `POST /api/presence/faro/start|stop`; independent Faro zone in `GET /api/presence`, events `presence.faro` | P9.5 |
| `presence.alarm` | `POST /api/presence/alarm/arm|disarm`, events `presence.alarm` | P9.5 |
| `presence.history` | bounded 120-bucket `csi.history` in `GET /api/presence` | P9.5 |
| `fido2` | simulator/mock, plus the opt-in `twatch_ultra_fido` build: `GET /api/fido2`, `POST /api/fido2/register|authenticate|remove`, `GET /api/fido2/credentials`; USB CTAPHID transport and internal-flash storage are built but unvalidated on hardware, so the default watch build still hides it | P9.6 |
| `evil.portal` | `GET /api/evilportal`, `POST /api/evilportal/start|start-twin|stop|clear`, `GET /api/evilportal/captures` | P9 |
| `evil.portal.customTemplates` | `POST /api/evilportal/templates/reload`; validated pages under `/sd/data/evilportal/portals/` | P9.2 |
| `evil.portal.karma` | `POST /api/evilportal/karma-scan|start-karma`, `GET /api/evilportal/karma` | P9.2 |
| `evil.portal.clone` | `POST /api/evilportal/clone`; status `cloning`, `cloneName`, `cloneSsid`, `cloneBytes` | P9.3 |
| `evil.portal.verify` | `PUT /api/evilportal/settings` `verify`; per-capture `verification` and `verifiedOk`/`verifiedBad` counters | P9.3 |
| `evil.portal.coherentTwin` | `POST /api/evilportal/start-twin` with `coherent:true` and operator-known `psk` | P9.3 |
| `deauth.flood` | `GET /api/deauthflood`, `POST /api/deauthflood/start|stop` | P9 |
| `deauth.campaign` | `POST /api/deauthflood/campaign/start|stop`; bounded per-target `progress` | P9.4 |
| `deauth.health` | accepted/failed counters, PMF-limited outcomes and `reconnect` telemetry | P9.4 |
| `beacon.spam` | `GET /api/beaconspam`, `POST /api/beaconspam/start|stop` | P9 |
| `beacon.campaign` | `POST /api/beaconspam/campaign/start|stop`; bounded per-SSID `progress` | P9.4 |
| `beacon.health` | accepted/failed counters and `reconnect` telemetry | P9.4 |

## Test hooks (simulator and mock only)

Compiled only without `ARDUINO`; the watch never has them, except `/api/_dev/soak` in a measuring build
(`-D LILYGO_DISP_PERF`).

| Route | What it does |
|---|---|
| `GET /api/_dev/pin` | opens pairing like the Web page does, and returns the PIN |
| `POST /api/_dev/pairing` | `{open}`: open or close pairing |
| `POST /api/_dev/sd` | `{present}`: insert or remove the simulated card (F3 in the simulator window does the same). In the simulator also `{works_up_to_hz, try_ms, block_ms, room_blocks, can_be_read, has_free_count}` for a card with faults (`SimulatedCard` in `services/storage/storage.h`), and `unseen: true` for one that the watch has to find by itself |
| `GET /api/_dev/input` | the last `/api/input` body |
| `POST /api/_dev/theme` | `{preset}` 0–7: switch the watch's colour preset |
| `POST /api/_dev/app` | `{name}`: act as if that app were open on the watch (its id or any name it had; `""` for none), for the `busy` answers |
| `POST /api/_dev/wifi-scan` | `{outcome, empty?}`: how the desktop's next Wi-Fi scan ends, `complete` or `failed`, in the mock also `stopped`; in the simulator an app that pauses the scans does that (`POST /api/_dev/pauses`). `empty:true` lets a complete one find nothing. In the simulator it holds for the next scan of any tool |
| `POST /api/_dev/ble-scan` | `{outcome, empty?}`: how the desktop's next Bluetooth scan ends, `complete`, `failed` or `stopped`; `empty:true` lets a complete one hear nothing (mock only) |
| `POST /api/_dev/refuse` | `{resource}`: the next time that resource is taken it is refused. `Firmware slot`: the next commit or roll-back of the firmware (the mock knows only this one). `Wi-Fi setup`: the next setup from a phone does not start |
| `POST /api/_dev/lora` | `{text}` or `{data_b64}`, `rssi?`, `snr?`: a packet arrives (when `listen` is on). In the simulator the open Mesh app hears it when the desktop does not use the radio |
| `POST /api/_dev/nfc` | `{uid?, type?, text?}`: a tag is held to the reader (while it scans). `{wifi:"name"}`: a tag with that network, so the watch asks whether to connect (simulator only) |
| `GET /api/_dev/display` | `{dark, backlight, has_faded_in, may_go_dark}`: whether the shell has the display dark, the level of the backlight (0–255), whether the last light over a dark app came with the fade or at once, and whether nothing asks it to stay lit (simulator only) |
| `POST /api/_dev/battery` | `{mv?, usb_mv?, missing?, gives_power_out?, refuse_shutdown?, read_every_ms?, countdown_ms?, put_off_ms?}`: what the battery and USB read from now on, in millivolts (0 or left out: no answer, no USB). `missing:true`: the chip says that there is no battery, and measures `mv` all the same. `gives_power_out:true`: it feeds its USB port itself, as the pager can. With one of the three times the low-battery warning starts from the beginning with them; those left out are as on the watch (5000, 30000, 300000). `refuse_shutdown:true`: it refuses to switch off. All three hold until the next call (simulator only) |
| `GET /api/_dev/battery` | `{shown, seconds_left, shutdowns, sleeps, restarts, may_go_off, running}`: whether the low-battery page is there, its countdown, how often since the start the power would have gone, the watch slept deeply or started again because a person or the empty battery ended it (not after new firmware or "reboot" from the desktop), whether nobody writes something that has to be finished first, and what goes on that the watch asks about before it ends: a list of `"update"`, `"transfer"` and `"recording"` (simulator only) |
| `POST /api/_dev/button` | `{press}`: the button of the watch, `click`, `double` or `long`, for the display and for an app that listens to it (simulator only) |
| `POST /api/_dev/close` | closes the open app from outside. An old app only ends in its own back handler: 409 `conflict` for it, and when none is open (simulator only) |
| `POST /api/_dev/link` | `{peer?}`: a fake watch appears in range (default one), or `{rx:{name,size}, slow?}`: a file is sent to this watch, in the simulator always the same one; `slow:true` piece by piece, for about a second (simulator only) |
| `POST /api/_dev/hid` | `{available}`: pretend the USB keyboard is or is not enumerated by a host |
| `POST /api/_dev/fido2` | `{available, reset?}`: enable the fake transport or clear fake credentials |
| `POST /api/_dev/sniffer` | `{count?}` injects fake beacon frames while capturing; `{kind:"beacon"\|"probe"\|"deauth"\|"management"\|"data"\|"eapol", msg?:1-4, count?}` injects typed frames for the filter and EAPOL handshake checks |
| `POST /api/_dev/presence-csi` | `{zone?:"router"\|"faro", pattern:"stable"\|"motion", count?:0-500, advance_ms?:0-600000, rssi?, mac?}` drives the selected real simulator detector with synthetic CSI profiles, on the UI thread as on the watch (503 `busy` if it stays busy past 3 s); `advance_ms` tests holds, Faro TTL, alarm delays/timeouts and the bounded graph |
| `POST /api/_dev/presence` | `{mac?, name?, rssi?}` injects a nearby ESP-NOW peer while peer discovery is active |
| `POST /api/_dev/evilportal` | `{action:"creds"|"client"}` injects portal activity; `{action:"probe", ssid, mac?, hits?:1-100, rssi?, channel?}` injects directed probes; `{action:"clone", ok}` completes a clone; `{action:"verify", valid?, error?}` resolves the pending PSK check |
| `POST /api/_dev/deauthflood` | `{action:"fail-target"}` fails only the running campaign target |
| `POST /api/_dev/beaconspam` | `{action:"fail-target"}` fails only the running campaign SSID |
| `POST /api/_dev/wifi-switch` | `{on}`: the user's Wi-Fi switch (the quick-settings tile) turned on or off and saved, as a tap does; answers like `GET /api/_dev/resources`, whose `wifi_switch` reports it. Off gives back only the switch's want on the Wi-Fi gate (simulator only) |
| `GET /api/_dev/resources` | `{app, held, holders, gates, wifi_switch, message_open, lvgl_blocks}`: the open app (`""` for none), what is held for it, how many hold each shared resource, the state of the Wi-Fi gate and of the user's Wi-Fi switch, whether a message is on the screen, and how many blocks of memory LVGL holds: widgets, styles and timers that a closed app leaves behind make it grow with each opening. Only `app` while the UI thread is busy (simulator only: the mock opens no apps, and the tests know it by the missing hook) |
| `POST /api/_dev/sample` | `{action}`: `open` the sample app, which only the simulator has (`examples/factory/apps/sample/`), `open_whole_screen` without a title bar, or `open_without_memory` left for its widgets; `open_as_recorder`, `open_as_player` and `open_as_mic` open it holding what those apps declare, most of which the simulator does not have; `page` pushes a sub-page, `field` puts the focus in its text field, `work` starts work that lasts until it is stopped, `fail` work that fails, `close` taps its close button twice. Answers `{trace: [...], timers, on_tile, blocks, work}`: what happened to it so far, how many LVGL timers there are, how many pages are on the tile that apps are shown on, how many blocks of memory the shell holds for it (its three declared buffers and the reserve for closing, which goes first), and `idle`, `busy`, `done`, `failed` or `closed`; so does `GET /api/_dev/sample` (simulator only) |
| `POST /api/_dev/parts` | `{card_ms?, player_stop_ms?, lora_send_ms?, mic_silent_ms?, walk_steps?}`, each 0–10000: from now on a step on the card takes `card_ms` longer (0), music plays on for `player_stop_ms` after it was told to stop (0), a LoRa packet is on air for `lora_send_ms` (100), and the microphone delivers nothing for the next `mic_silent_ms`. `walk_steps`: that many steps are walked now, seen only by a counter that is on (simulator only) |
| `GET /api/_dev/parts` | `{lora: {receiving, sent}}`: what the simulated radio itself does, whoever has it: does it receive, and how many packets it has sent since the start (simulator only) |
| `POST /api/_dev/memory` | `{free, largest}`: what internal RAM reads from now on, in bytes. An open app's declared internal buffers are taken off `free` and have to fit into `largest`; `{psram, psram_largest?}`: the free PSRAM (4 MB), and how much of it is in one piece; without `psram_largest`, all of it. The rest is in small pieces, for blocks of up to 4 KB. LVGL takes all its memory off it, as do declared large buffers and the reserve for closing, and the page of an app and a message ask whether there is room. With too little left, a check of LVGL fails and the simulator ends, where the watch restarts; when a picture layer does not fit, the UI thread hangs instead (LVGL 9.5.0: Music Eyes with 4 MB free and 20,000 bytes in one piece); `{fail:{size, caps}}`: an allocation fails on the task `sim-task`; `{settle_ms}`: how long after a close an app's change is taken (15000). Bad or missing fields → `400`. The mock takes all of them, but has no apps to open |
| `POST /api/_dev/soak` | `{apps:[names], times:1-1000, open_ms:0-600000, settle_ms?:0-60000}`: open each app like a tap, hold it, close it with the back swipe and wait until memory has settled, `times` times, one app after the other. It runs by itself, because Bluetooth apps take Wi-Fi down. `400` missing or bad fields, `404` unknown app, `409` while one runs: none of them changes anything. `settle_ms`: how long after a close memory is compared in this run; without it 15000, as outside a run (in the simulator what `POST /api/_dev/memory` set). `{stop:true}` closes the open app and ends it. Simulator and measuring build; used by `tools/soak_test.mjs` |
| `GET /api/_dev/soak` | `{state, app, rounds_done, times, settle_ms, apps_done, apps, not_opened, plan:[names], results:[…], known:[names]}`. `state`: `idle`, `clearing` (an app was left open), `waiting`, `holding`, `closing`, `done`, `stopped`, or `stuck` (`app` did not close, the rest was not tried). `plan` are the apps of the run started last and `results` what its rounds showed so far, one entry per app with the fields of `apps` in `GET /api/memory`, but counted from the start of the run. Both stay after its end, until the next start or a restart. `known`: the names `apps` takes |
| `POST /api/_dev/network` | `{down_ms, emit?, unasked?}`: after the answer, the network link goes down for `down_ms` (100–10000) as when Wi-Fi pauses: no connections, the tools and automation keep running, `emit` is published meanwhile; then it comes back with the same PIN and paired browsers. Open requests get 0.3 s to finish, then they are cut off; the link stays up, with a line in the log, while a firmware upload runs, or when they or the server do not end. `unasked`: the link goes down all the same, as when nobody wants Wi-Fi any more; the server then runs on without a network (simulator only) |
| `POST /api/_dev/pauses` | `{services:[…], open_ms, bluetooth?}`: the sample app opens a moment after the answer, pauses these services while it is open (`background_scans`, `audio`, `web_desktop`, `wifi`), holds Bluetooth too with `bluetooth:true`, and closes after `open_ms` (1–10000). Of the apps, only WiFi and WiFi Analyzer pause something, the background scans. `GET /api/_dev/resources` has the open app's in `paused` and, in `list_problems`, the apps whose list contradicts itself; the rest is in `GET /api/logs`: `paused for`, `back after`, `refused`. The mock has no apps: it only sends the event for `web_desktop` or `wifi`, drops every connection and answers nothing for `open_ms` |
| `POST /api/_dev/ui-busy` | `{ms}` 1–10000: after the answer the UI thread does nothing else for that time (simulator only) |
| `POST /api/_dev/swipe` | `{x, y, via_x, via_y, x2, y2, rest_ms?}`: a finger that goes to one place first, rests there for `rest_ms` (0–60000, default 100), and goes from there to where it is lifted, about 0.35 s with the default. With the same place three times it is a finger that only holds. A standstill of the UI uses up no more than 90 ms of the rest (simulator only) |
| `POST /api/_dev/server` | `{off_ms}` 100–10000: after the answer the web server is switched off, as on the watch's own page for it, and on again after that time, with the same paired browsers (simulator only) |
| `POST /api/_dev/slow` | `{ms}` 1–10000: answers after that time and does not notice a cut connection, like a request that does not end when the network link goes down (simulator only) |

The simulator and the mock also fake the hardware: a GNSS fix walking slowly around one spot, a slowly turning IMU, Wi-Fi and BLE devices, a LoRa station that answers each packet with `ack: <text>`, a recording of a tone, playback that lasts as long as the file, a fake watch in range for the link, a USB host for the keyboard, and an OTA write that progresses but never reboots: a commit or a roll-back changes the names of the two slots.

The mock can also act as the release server for the simulator (`--dl <dir>`): it serves `<dir>/<file>` at `/dl/<file>` with `Range`, and with `--dev` adds `POST /api/_dev/dl {cut_after?, status?}` (cut the next download off, or answer a status) and `GET /api/_dev/dl-log`. The simulator downloads only when `TWATCH_SIM_DESKTOP_URL` is set (plain HTTP).
