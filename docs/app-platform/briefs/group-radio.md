# Group "radio and microphone": Recorder, Mic, LoRaWAN, LoRa Hub

One file per app: `recorder.md`, `microphone.md`, `lorawan.md`, `lora-hub.md`. Paths are relative to `examples/factory/`.
Read at commit 8880d31 of `unit/owners` (not merged when this was written; its files were still being changed: check the owners again after the merge). By reading only: nothing was built, run, recorded or sent.

## 1. What the apps share, and what should be built first

| What | Where | Needed by | Others with the same need |
|---|---|---|---|
| Microphone: open, read samples, gain, channels, close | service, e.g. `services/microphone` | Recorder, Mic | Music Eyes, Walkie, desktop recorder. Exists three times: `hal_microphone_waveform.cpp`, `web_tools_hw.cpp:485-558`, `ui_recorder.cpp` |
| Loudness and removal of the constant part; WAV header | same service, no hardware | Recorder, Mic | desktop recorder |
| Speaker and volume (one value for the whole watch) | service | Recorder | Walkie, Player, desktop |
| LoRa radio: parameters, their lists, send, sent, receive, continuous wave, antenna switch | service `services/lora_radio` over `hw_sx1262` and its siblings | LoRa Hub | desktop LoRa, Walkie, Sub-G, later Mesh |
| Worker task that may outlive the screen and gives the radio back at its end | contract, `lifecycle/` | LoRaWAN | not looked at |
| Level row, pill, menu row (BLE unit), text page, toast, hold with hint, message box, picker and text field on a row | `ui_kit` | all but Mic | most apps |
| Small options kept until restart | `services/kept_until_restart` (in the BLE Scanner unit) | LoRa Hub: payload, antenna | – |

- LoRaWAN does **not** fit on `services/lora_radio`: it needs RadioLib's object for `LoRaWANNode`. Keep that in its own `infrastructure/`; only the owner is common.
- A first version of each service may only wrap today's functions and leave other users alone. Then no foreign file changes.
- The simulated half matters as much as the real one: a tone for the microphone, and the desktop's simulated air (`web_tools_hw.cpp:271-400`) for the radio.
- `hold_to_confirm.cpp:156-157`: without memory a hold row acts on a plain tap (found for Power). Here it would start CW, delete a profile, or reset the session.
- The desktop's texts "Close <name> on the watch…" and the owners use the names of the apps: do not rename.
- `ui_radio.cpp` and `ui_audio.cpp` seem to belong to no app any more. Check, then delete.

## 2. Pictures before the rewrite

Today there are only two, and both show an error (`mic-0`, `lora-hub-0`). No flows exist in `tools/app_screens/`. Two ways:
- **Simulator.** LoRa Hub: report the radio as present (`HW_RADIO_ONLINE` in `hw_get_device_online`, `hal_interface.cpp:3168`); its radio functions already succeed there without doing anything. Mic: a tone. Recorder and LoRaWAN: remove two `EXCLUDE_…` lines in the sibling repository LilyGoLib-PlatformIO, plus stand-ins for SD, RadioLib and codec for the *old* code, which may be much work.
- **Watch**, `/api/screen` with taps by `/api/input`: works for all four, sends real packets in LoRa Hub, needs the user's word.

Recommendation: LoRa Hub in the simulator, the other three from the watch. Texts with time, signal and counters differ each time.

## 3. LoRa Hub in steps, each leaving a working app

An app is either old or on the contract, there is nothing in between. So the old app is emptied step by step, and only the last but one step switches it.

| Step | What | How it is proven | Size (guess) |
|---|---|---|---|
| 0 | Radio present in the simulator, flow `lora-hub.json`, pictures of every screen of the old app | pictures exist | small |
| 1 | `services/lora_radio` with a real and a simulated half; the old app calls it | same pictures, web tests, one packet each way on the watch | 300–400 lines |
| 2 | `domain/`: profile and its text, factory list, lists, interval, network ID, time on air, state texts. The old file uses them, its own copies go | tests without a screen, with texts of stored profiles from before | 400 |
| 3 | `application/ProfileBook` with the Preferences store. Old app uses it | tests; profiles of the watch are still there after a flash | 250 |
| 4 | `application/RadioSession`: modes, sending, receiving, counters, with a clock given from outside. Old app calls it from its timers | tests with simulated radio and time; Listen, Chat, Auto TX, CW by hand | 350 |
| 5 | Screens as classes without statics, one file each, for the watch: list; chat with message and CW page; editor. Still opened by the old entry | pictures after each screen (three commits) | 900 |
| 6 | The same for the other boards' screens, with "Send" on release if the user agrees | pictures of the pager and S3 simulators, build of each board | 500 |
| 7 | Description on the contract, `ui_lora_hub.cpp` and the adapter's entry deleted, lines of the exceptions list deleted | opened and closed 20 times, memory back to the start, closing from each state | small |
| 8 | Check by a person on the watch with a second LoRa device | – | – |

- Steps 2 and 1 can go at the same time (no common code but the old file: merge one after the other). 3 and 4 likewise after 2. The three screens of step 5 share the old file: one agent, one after the other.
- Do not start 5 before 3 and 4 are in: otherwise the screens are written twice.
- The architecture check may refuse new-style files that are used by an old one. Not tried; if so, let the old app own the new objects through one small file.

## 4. What can be rewritten at the same time

- After the services exist, **all four**: their own files have nothing in common.
- Before that: Recorder and Mic both need the microphone service, so build it first or let one agent do both, Mic first (small, simple). LoRaWAN needs no service, but the worker that outlives its screen.
- Files they all touch for a few lines, so merge one after the other: `apps/app_list.cpp`, `shell/tests/app_table.h`, `tools/architecture_exceptions.txt`, `tools/run_app_table_host_test.sh`, `tools/run_lifecycle_host_test.sh`, `docs/testing-coverage-map.md`; `shell/old_apps/media_apps.cpp` (Recorder and Mic), `shell/old_apps/radio_apps.cpp` (LoRaWAN and LoRa Hub).
- Music Eyes and Walkie, when their turn comes, must not run beside the microphone service.
- Only one agent at a time can test on the watch, and only one can use the radio.

Order: microphone service → Mic → Recorder; beside it LoRa Hub 0–7; LoRaWAN last, because of the worker and the network needed for its check.

## 5. Faults of today that matter most (all others in the files of the apps)

1. Mic: error without a way back, and its text is nearly black on black.
2. LoRaWAN: closing is refused during a join; sending freezes the screen for seconds, also by itself with Auto Uplink.
3. LoRaWAN: invented temperature and position are really transmitted.
4. LoRa Hub: a profile name with "|" loses the profile for good.
5. LoRa Hub: a refused message is lost; long texts with accents are cut.
6. Recorder: "Stop" right after "Record" is lost; closing holds the screen for up to about 5 s; the buffer may be freed while a task uses it.
7. Recorder: a task that cannot start leaves the page on "Stop" for ever; other failures say nothing.
8. LoRa Hub on boards without the watch screens: "Send" acts when touched. **Not on the watch**: correct "Known problems" in `docs/app-platform-status.md`.
9. The antenna chosen in LoRa Hub stays for LoRaWAN and the desktop, without being shown there.
10. `hw_sx1262.cpp:346`, `:359`, `:372`: index one past the end is let through.

A UI thread that is held for 20 s restarts the watch (`HW_UI_WATCHDOG_MS`, `hal_interface.h:1310`). None of the above should reach it; LoRaWAN with several repeats of an uplink was not worked out.

## 6. Questions for the user

Until they are answered the rewrite keeps what is there today.

Recorder
1. The summary promises a WAV file, but the recording is gone after closing. Correct the text, or save it?
2. Playback is always at volume 85, whatever the row says. Use the chosen volume?
3. May closing stop the sound at once? A message when recording fails?

Mic
4. The error must change a little in any case (it gets a title and a back button). Readable text in the normal style?

LoRaWAN
5. Closing during a join: may the app close at once while the join ends unseen, with the radio busy for some seconds more?
6. May sending go to the background, so that the screen stays alive?
7. Invented values: send "missing" instead, or keep them for tests? A server may rely on the packet.
8. Should the example keys be refused? Should interval and Auto Uplink be remembered?

LoRa Hub
9. Swipe back in the editor discards without asking: keep, ask, or save?
10. Auto TX and CW go on with a dark screen and without a limit on air time: keep? Radio rules (in the EU often 1 % or 10 %) are the person's own task today.
11. Put the antenna back to "Built-in" on closing?
12. "|" in names: refuse, or replace? Keep the typed text when a message is refused? "Send" on release on the other boards?

For all
13. May the simulator include Recorder and LoRaWAN (a change in the sibling repository)?
14. May the "before" pictures be taken from the watch, and may LoRa Hub send real packets for them?
15. Is there a second LoRa device and a LoRaWAN network for the checks at the end?
