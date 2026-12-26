# To try on the watch: everything merged up to the end of milestone 2 (2026-12-26)
Web server stop (look for "[web] the server stopped after"):
1. Download a 20 MB file, open BLE Scanner, 5 times: opens within about 1.5 s.
2. Desktop page idle, open and close BLE Scanner 20 times (soak_test.mjs): page reconnects, RAM the same.
3. A client that does not read /api/events, then BLE Scanner: "answer 300 (limit)".
4. A half request (printf 'GET /api/ca' | nc), left open, then BLE Scanner: opens.
5. Firmware upload, then BLE Scanner: refused, the upload finishes.
6. Web desktop off during a download and on again at once, 5 times.
7. Phone setup with the server off, leave it: server off.
8. Mirror the screen, open BLE Scanner.
9. LAN scan on the watch plus a UDP burst from the Mac: Monitor goes on, web desktop can be switched off (lwIP fault if not).
BLE Scanner:
1. Open, swipe back after 1 s, 10 times: no restart, RAM back.
2. 15 s desktop scan, open the app after 3 s: app lists, desktop gets a partial result; with the app open a desktop scan is refused.
3. Sentinel on, app open 5 min, "Scan now" and "Active scan" 20 times; Sentinel still reports afterwards.
4. Scanner, BLE HID with a computer, Sentinel, scanner again: devices each time.
5. Change the time by an hour during a scan: ends as usual.
6. S3 and pager with real devices (needs those boards).
Shared parts and exclusive mode:
1. Desktop plays music through the watch, open Player: opens at the first try (before the fix: "Speaker is in use by the web desktop."). The same with Recorder and NES.
2. How long Bluetooth takes to shut down (over 400 ms an app that pauses scans is refused while the desktop scans).
3. Desktop scan or Sentinel running, open WiFi, WiFi Analyzer: they open, show the full list of networks, and the scans come back after closing.
4. WiFi Analyzer opened right after a desktop Wi-Fi scan starts, 10 times: a late driver may leave it a partial list.
