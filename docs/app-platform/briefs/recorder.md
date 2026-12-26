# Recorder: inventory

Read at `unit/owners` 8880d31; paths are relative to `examples/factory/`. By reading only, nothing was run. Shared parts, questions and order of work: `group-radio.md`.

## 1. Files

| What | Where |
|---|---|
| The app | `ui_recorder.cpp`, 795 lines, all of it |
| Description of today | `shell/old_apps/media_apps.cpp:52-61`; past name `app_past_names.cpp:27`; expected table `shell/tests/app_table.h` |
| Used, shared | volume `hal_interface.cpp:3896` (set), `:3907` (get); number of channels `:3943`; microphone source `:3977-4011` (T-Deck V2 rev07 only) |
| Used, library | `AudioInputIf` / `AudioOutputIf` (`playWAV`: opens, one blocking write, closes; `AudioOutputIf.h:119-150`) |
| Exceptions to delete | the entries of `ui_recorder.cpp` in `tools/architecture_exceptions.txt` |

`ui_audio.cpp` is a different, unused page. `web_tool_recorder.cpp` is the desktop's own recorder (section 4) and does not belong to this app.
Not in the simulator: the sibling repository's `platformio.ini` sets `-D EXCLUDE_AUDIO_RECORDER` (about :324-331).

## 2. What a person notices

### Watch (`FACTORY_WATCH_UI`, build :536-590)
From top to bottom, on one page titled "Recorder":
1. Time, Montserrat 48, accent colour: "00:00 / 00:05" (:156-177).
2. Pill "Record" with the audio symbol.
3. Pill "Play", disabled until there is a recording.
4. Card "Microphone" with "Level N%" and a bar. Visible **only while recording** (:209-213).
5. Card with a level row "Volume", 0–100, which opens the full-screen −/+ page (:585-587). Its first value is `hw_get_volume()`.

| State (:193-218) | Record pill | Play pill |
|---|---|---|
| Idle, nothing recorded | "Record" | "Play", disabled |
| Recording | "Stop", fully opaque | disabled |
| Playing | "Record", disabled | "Playing", disabled; playback cannot be stopped |
| Idle, with a recording | "Record" | "Play" |

- A recording ends at 5 s, on "Stop", or when the buffer is full. A new recording replaces the old one.
- **Nothing is saved to a file.** The recording is in memory and lost on closing (:19-23, :261-268).
- 16 kHz, 16 bit, as many channels as the codec has (watch: 1, `src/LilyGoWatchUltra.h:554`).
- Level: RMS against 1000, with the constant part removed on boards with a PDM microphone (:29-35, :120-154).
- Playback first sets the volume to **85** (:361), whatever the row says. The row keeps the old number until the app is opened again.
- Back/swipe closes from every state. During recording it stops it; during playback the screen stands still until the sound ends (at most about 5 s, waits up to 6 s, :701-744).
- No audio device: the function returns without building a page (:757-760), so what is seen is an empty tile (not sure what the adapter shows).
- Record fails (no memory, microphone does not open): back to idle at 00:00, **no message** (:269-292).
- Refused by the shell when the desktop has the microphone or speaker: the shell's texts, not the app's.
- With a dark screen the app goes on; it does not ask the watch to stay lit.

### Other boards (:592-695, :407-445)
- The microphone is open all the time while idle, and the level moves without recording. It is read on the UI thread by the timer, 160 bytes at a time.
- Time in 28 pt, "00:00", without the limit. "Record" and "Play" are 90×36 buttons in a row.
- The stop button is drawn at 40 % opacity while recording but can be tapped. While playing, Play reads "Stop" and does nothing.
- Volume is a slider in the page.
- `USING_TOUCHPAD`: calls `create_floating_button` (:780-784), which has done nothing for a long time (`ui_tools.cpp:948-952`); leave it out.
- T-Deck V2 rev07 (`:551-558`): label "Source: Internal" / "Source: 3.5mm".

## 3. What it holds

| What | Size | Where | Until |
|---|---|---|---|
| Recording with WAV header | 44 + 5 × 16,000 × 2 × channels: 160,044 bytes on the watch, 320,044 with 2 channels | PSRAM, allocated at each Record (:261-268) | next Record or closing |
| Task "rec", stack 4,096, priority 1 (:479) | 4 KB internal | reads 320 bytes per round (:307) | recording ends |
| Task "play", stack 4,096, priority 1 (:495) | 4 KB internal | one blocking `playWAV` | sound ends |
| Timer 100 ms (:778) | – | time, level, states | closing |
| Microphone, speaker | – | `recording_app_resources` (`core/lifecycle/watch_parts.cpp`) | closing |
| Statics :40-79 | about 110 bytes in total | flash image: 5.4 KB code | always |

All statics must become members. Nothing is stored. Not sure: whether the volume survives a restart; no code that stores it was found in `hw_set_volume`.

## 4. Others that touch the same thing

- Desktop recorder: `web_tool_recorder.cpp` (379 lines): `/api/recorder`, `/start`, `/stop`, event `recorder`. It writes `/sd/data/recordings/rec-*.wav`, up to 600 s. It shares nothing with this app but the microphone. While the app is open it answers 503 "Close Recorder on the watch to use it here". Keep the name "Recorder", the text is made from it.
- Opening the app ends a desktop recording properly. If the app is then refused for memory, the recording has already ended (accepted earlier).
- Volume is one value for the whole watch: the desktop player shows and changes the same (`web_tool_audio.cpp:115-129`).
- Walkie uses the same resources and also sets 85 (`ui_walkie.cpp:1234`).
- No automation rule names this app (none found).

## 5. Description under the contract

- id `recorder`, name "Recorder", Media, summary and icon as today (the summary promises a WAV file, see questions), `TitledPage`, `recording_app_resources`.
- `is_available` as today (build flag only).
- Buffer `{"recording", 160,044 × …, Large}`. **Doubt:** the size depends on the number of channels, which is asked at run time today. Either a constant per board or the larger size for boards with 2 channels.
- Consequence to know: the memory is then taken from opening on, not from the first Record. An app that cannot have it is refused by the shell, while today it opens and Record silently fails.
- `min_free_internal` for one stack of 4 KB plus the page; `min_largest_internal` at least 4 KB plus a reserve. Measure, do not guess. Only one of the two tasks lives at a time.

## 6. Proposed split

| Part | Content |
|---|---|
| `domain/` | recording length and limit, time text, level from samples (RMS, removal of the constant part), WAV header; state machine idle/recording/playing with "has a recording" |
| `application/` | `Recorder`: record, stop, play, close; interfaces for microphone, speaker, volume; work in its own task |
| `infrastructure/this_watch/` | codec and PDM, task: `BackgroundTask` (`services/background_task/`; sample: `apps/sample/application/sample_work.h`) |
| `infrastructure/simulator/` | 440 Hz tone as microphone (the desktop's shim has one, `web_tools_hw.cpp:485-558`), a speaker that takes the time of the sound |
| `ui/` | `recorder_watch_page`, `recorder_plain_page`; both draw one state object |

- Web part: none.
- Missing in `ui_kit`: level row (`ui_create_card_level`), pill (`ui_create_card_action`), slider preparation for the encoder.
- Missing service: microphone, speaker, WAV header (see `group-radio.md`).

## 7. Corner cases that need a test, and today's faults

Tests: stop at the limit; stop by hand; Stop before the microphone is open; second recording replaces the first; Play with a very short recording; closing in each of the four states, right after Record, and right before the sound ends; task cannot be created; microphone does not open; no buffer; 2 channels; opened and closed 20 times.

Faults (behaviour of today, do not change silently):
1. A "Stop" or a closing right after "Record" is lost, because the task clears the stop flag again when it has opened the microphone (:302). Closing then waits for the whole 5 s.
2. After waiting 6 s, closing frees the buffer though a task may still use it (:701-744). The contract's rule for closing covers it.
3. `xTaskCreate` is not checked (:479, :495): if it fails the page stays on "Stop" or "Playing" for ever.
4. Closing during playback holds the UI thread for up to about 5 s, and with it the board lock.
5. Playback overrides the chosen volume and never puts it back.
6. Failed recording is silent.
Faults 1–4 disappear with a correct rewrite and are not decisions; 5 and 6 are questions.

## 8. Baseline pictures

None: the app is not in the simulator build ("not in this build" in both logs). Needed before the rewrite: idle without recording, recording with the level card, idle with a recording, playing, volume page. Way to get them: `group-radio.md`, "Pictures".
