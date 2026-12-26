# LoRa Hub: inventory

Read at `unit/owners` 8880d31; paths are relative to `examples/factory/`, and `:n` without a file is `ui_lora_hub.cpp`. By reading only, nothing was sent. The steps of the rewrite, shared parts and questions: `group-radio.md`.

## 1. Files

| What | Where |
|---|---|
| The app | `ui_lora_hub.cpp`, 2,821 lines, all of it; about 25 KB code |
| Description of today | `shell/old_apps/radio_apps.cpp:72-81`, only in builds without a CC1101; past names "LoRa", "LoRa Hub" (`app_past_names.cpp:71-72`); `shell/tests/app_table.h:194` |
| Radio, shared | `hw_sx1262.cpp` (481 lines; parameters :50, defaults :124, send :154, sent :199, receive :229, lists :312-376). The same functions in `hw_lr1121`, `hw_sx1280`, `hw_cc1101`. Spectrum :378-479 is not used here |
| Antenna switch | `hal_interface.cpp:5888`, boards with `HAS_USB_RF_SWITCH` (watch: yes) |
| Types and limits | `hal_interface.h:53-55` (920 MHz), `:216-233`, `:408-432` |
| Exceptions to delete | lines 29 and 221 of `tools/architecture_exceptions.txt` |

## 2. What a person notices

One page whose content is cleared and rebuilt (:1132): list, chat, editor. On the watch "LoRa CW" and "Message" are pushed pages.

### No radio (:2764-2786)
Card "No LoRa radio found" / "Restart the watch to try again". Back works.

### List "Profiles" (:1861-1977)
- Factory profiles "Factory 433", "868", "915", "920", "923": 22 dBm, SF12, CR5, network 0xCD, 1 s, bandwidth 62.5 kHz on the watch (:103-118). LR1121 and SX1280 also have 2.4 GHz ones.
- Up to 6 own profiles, then the row "Add profile". With 6: "Profile storage is full.".
- The active one is marked "Active". Tap opens the chat, long press the editor.
- Five quick taps on the title (gaps up to 600 ms) switch a hidden filter "only 920 MHz" on or off; it is saved (:2686-2723). Pager also: Alt+L five times (:2725-2753).
- Other boards: cards with a summary, a tag Factory/User, "Tap to open. Long press to edit." and a floating "+" (:1834).

### Chat (:2137-2201)
| Row | Content |
|---|---|
| State | see below |
| Frequency | "%.1f MHz" |
| Traffic | "Sent n · Got n"; before the first change "TX 0  RX 0" |
| Mode | Listen, Chat, Auto TX, LoRa CW |
| Payload | Counter, Fixed; only in Auto TX |
| Antenna | Built-in, USB Antenna |
| "Edit profile" | stops the radio, the chat is lost |

- First message "Factory test ready." or "Listening with this profile.".
- Bubbles, at most 24, the oldest goes (:27). Below each the time HH:MM:SS, for received ones "Signal %d dBm".
- Pill "Message" only in Chat: page with "Type a message" and OK, Yes, No, On my way, Call me, Where are you? (:2030). At most 140 characters. Sending closes the page.
- Auto TX sends at the profile's interval: a counter from 1 for each opening of the chat, or "LilyGo LoRa Factory".
- LoRa CW: page "Attach an antenna first" with the pill "Start CW", press and hold ("Hold to start"). Until then the row shows the old mode. Then "Continuous wave TX" in amber and the message "Continuous wave transmission started.". Other boards: message box "Antenna required", Enable CW / Cancel (:1686-1712).
- States: Starting, Listening, Chat, "Auto TX 1s Counter", Sending..., Sent, "TX busy", "TX failed %d: %s", "TX timer failed", "Radio config failed", "CW failed %d: %s" (:248-268).
- Other boards have the text field and "Send" in the chat (:2090-2130).

### Editor (:2480-2613), "New profile" / "Edit profile"
Name (23 characters), Frequency (those of the factory profiles, 433, 470, 842, 850, 868, 915, 923, 945, and the own one), Bandwidth, Power, Interval (1, 2, 5, 10, 30 s, Custom with "Seconds", at least 0.1), Spreading 5–12, Coding rate 5–8, Network ID (Private 0x12, Public 0x34, Custom, decimal or 0x…).
- A factory profile becomes a copy "X Copy", hint "Saved as a new profile". A new one is "User n".
- "Save"; own profiles also "Delete profile", press and hold ("Hold to delete"), then the toast "Profile deleted". Other boards ask "Delete this user profile?".
- Swipe back **discards without asking** on the watch (known, `docs/watch-ui-roadmap.md`, 8c follow-ups). Other boards ask "Save changes before leaving?" Save / Discard / Cancel.
- Errors: "Profile parameters are not supported.", "Factory profiles cannot be deleted.". An emptied name keeps the old one without a word (:2281-2284).

### Back and closing (:2662-2684)
Editor → where it came from; chat → list, radio stopped, messages and counters lost; list → closes. Closing sets the radio's defaults (:933-949). Nothing runs afterwards. **With a dark screen Auto TX and CW go on.**

### What is kept
| What | Where |
|---|---|
| active, factory, count, p0…p5, only920 | Preferences, namespace `loraHub` (:542-629) |
| own profile | text `name|freq|bandwidth|power|sf|cr|network|interval`, numbers as `%.3f` / decimal (:495-540). Older ones have one decimal place of bandwidth: repaired within 0.051 |
| payload, antenna | statics, until restart; the antenna switch also stays for other apps |

**A person's profiles must be there after the update:** same namespace, keys and text.

## 3. What it holds

- No task. All radio calls are on the UI thread, short, with `lockSPI`; the end of a packet is polled.
- Timers: receive 300 ms (:2200), end of sending 50 ms, Auto TX at the interval, delayed mode 120 ms on the watch (:1495-1530).
- Memory: 1,250 bytes static: 11 profiles of 48 bytes, receive 256, send 160; the messages are only in the widgets.
- Radio: `lora_app_resources`. Longest time for a packet is estimated, plus 1.5 s (:434-452).

## 4. Others that touch the same thing

- Desktop: `web_tool_lora.cpp` (347 lines): `/api/lora/config`, `/send`, `/log`, event `lora.rx`; `web/apps/lora/app.js`. Own settings in `<flash>/.web/lora.txt`, own log. The two do not see each other's packets. While LoRa Hub is open: 503 with its name.
- `tools/web_api_test.mjs:477` opens "LoRa Hub" by name for that test.
- Simulator: `web_tools_hw.cpp:271-400` has a simulated air (`web_hw_sim_lora_inject` :387) which only the desktop uses.
- LoRaWAN, Sub-G and Walkie use the same chip. `docs/mesh-roadmap.md` plans a Mesh app on the same radio layer: preamble length and packets with zero bytes.

## 5. Description under the contract

- id `lora-hub`, name "LoRa Hub", RF, summary and icon as today, `TitledPage`, `lora_app_resources`, `is_available` `board_has_lora_radio`, only when `EXCLUDE_CC1101_TOOL` as today.
- No radio: today the app opens and explains. Keep: "available" is about the board, not about the chip that answers. Check that the owner does not refuse first.
- Buffer: messages `{"messages", 24 × about 180 bytes, Large}`, if they move from the widgets into the app. No stack needed; internal need only the page.

## 6. Proposed split

| Part | Content |
|---|---|
| `domain/` | profile and its text form; factory list per chip; frequencies and other lists, interval, network ID; time on air; packets of Auto TX; list of messages; texts of the states |
| `application/` | `ProfileBook` (load, save, delete, active, filter; interface: store); `RadioSession` (modes, sending, receiving, counters; interfaces: radio, clock) |
| `infrastructure/` | Preferences store; radio through the service `lora_radio`; both with a simulated one |
| `ui/` | per screen one file: list, chat, message page, CW page, editor. The other boards' screens in their own files, picked as in `apps/qr-code` |

- Web part: none. The desktop's LoRa stays a tool of the web and uses the same service.
- Missing in `ui_kit`: menu row (in the BLE unit already), text page, text field and picker on a row, toast, hold with a hint, message box, pill.
- `LV_EVENT_ALL` / `DELETE` at :1057, :1893, :2012, :2121, :2223 are forbidden under the contract. A long press must not also count as a tap: find another way and test it.

## 7. Corner cases that need a test, and today's faults

Tests: old profile texts (one decimal place, broken, too many); 0 and 6 own profiles; delete the active one; the filter hides the active one; factory copy; each limit in the editor; interval 0.1; network ID "0x34", "52", nonsense; send while sending; no end of sending (time limit); mode change while sending; CW cancelled, started, left by back; 24 messages and one more; packet during the Message page; closing in each mode and from each pushed page; chip without USB antenna; opened and closed 20 times.

Faults:
1. "Send sends as soon as it is touched" (:1608-1617, :2124-2126) is true **only for boards without the watch screens**. On the watch the text field and that button are not built (:2099). Correct the entry in "Known problems".
2. A name with "|" cannot be read back: the profile is gone after reopening, and the next save removes it for good (:499, :616-623).
3. 140 characters can be more than 160 bytes: a text with accents is cut at 159 bytes, perhaps inside a character (:38, :1329, :2069).
4. A message refused with "TX busy" still closes the page; the text is lost (:2032-2039).
5. Errors when storing profiles are not noticed (:568-592).
6. Everything received within 200 ms after sending is dropped as an echo. Packets beginning with a zero byte count but are not shown; binary ones are shown as text (:1544-1549).
7. A power or bandwidth that is not in the list becomes the nearest when the editor opens (:775-790).
8. SF12 at 62.5 kHz takes seconds for a packet (worked out by hand: about 1.7 s for a short counter, 2.6 s for the fixed text): "1s" is not kept with factory profiles.
9. Limit checks of the lists use `>` instead of `>=` (`hw_sx1262.cpp:346`, `:359`, `:372`): one step past the end.
10. "Profile name is empty." can never be seen.

## 8. Baseline pictures

Only `lora-hub-0.png`, the card "No LoRa radio found". **No list, chat, message, CW or editor.** The simulator reports no radio (`hal_interface.cpp:3168`); its functions in `hw_sx1262.cpp` succeed without doing anything, so with the flag on, the old app would run there with all screens. That must happen before anything is rewritten: `group-radio.md`, "Pictures".
