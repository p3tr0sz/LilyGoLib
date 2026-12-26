# Mic: inventory

Read at `unit/owners` 8880d31; paths are relative to `examples/factory/`. By reading only, nothing was run. The id is `microphone`, the name a person sees is "Mic". Shared parts, questions and order of work: `group-radio.md`.

## 1. Files

| What | Where |
|---|---|
| The app | `ui_microphone.cpp`, 466 lines, all of it |
| Reading the samples | `hal_microphone_waveform.cpp/.h` (131 + 23), **shared with Music Eyes** (`ui_music_eyes.cpp:10-11`, `:245`) |
| Four microphones of the T-Deck | `hal_es7210_microphone.cpp/.h` (173 + 32), also shared with Music Eyes |
| Description of today | `shell/old_apps/media_apps.cpp:63-72`; past name `app_past_names.cpp:84` |
| Source of the microphone | `hal_interface.cpp:3977-4011` (T-Deck V2 rev07 only) |
| Exceptions to delete | the entries of `ui_microphone.cpp`; 126 and 153 belong to the shared hal files, not to this app |

## 2. What a person notices

### Watch
- Page titled "Mic" with one card that fills it. In it one track: label "MIC" at the top left, a centre line, and a wave drawn twice, as a wide soft "glow" and as a thin line.
- 96 points across, moving left (:18). Every 50 ms (:452) 512 frames, 32 ms of sound at 16 kHz, are read and give 16 new points, as pairs of minimum and maximum. So 18 of 50 ms are never seen.
- Height is amplified ×5 (:152). The glow follows the loudness: level / 5000 limited to 0..1, smoothed with 0.45 upwards and 0.14 downwards; opacity 25 + 85 × loudness, width 5 + 6 × loudness, and the border of the track gets opacity 30 + 80 × loudness (:180-188).
- Colours follow the theme at once, also while open (:58-97, compared at every tick).
- No buttons, no texts besides the label, nothing is saved. Back/swipe closes at once.
- With a dark screen it goes on reading.

### Error
If the start fails, the page is deleted and a bare label **"Microphone start failed"** is put in the middle of the tile (:375-386):
- no title, no back button. This is the known problem "no way back";
- the text is nearly black on black: in `mic-0.png` its colour is (32,32,32). A person sees an empty screen;
- the start is not undone (stop is not called).
In the simulator this is always so: the start returns false without `ARDUINO` (`hal_microphone_waveform.cpp:63-84`).
If reading fails later, the wave stops; there is no message.

### Other boards
- 2 channels: two tracks, "MIC1" and "MIC2".
- T-Deck with ES7210: four toggle buttons MIC1–MIC4, at first 1 and 3. The last one that is on cannot be switched off (:308-334). A microphone that is switched on starts with an empty wave. The choice is not kept.
- T-Deck V2 rev07: card "Input" with "Source" (:412-418).
- 240×240 (T-Watch S3): no padding, no radius, no scrolling (:404-410).

## 3. What it holds

| What | Size | Where |
|---|---|---|
| `wave_points`, 4 × 96 `lv_point_precise_t` (:29) | 3,072 bytes with 8-byte points; not sure about the type's size on the device | PSRAM, never freed |
| `wave_history` (:31) | 768 bytes | internal, static |
| `s_pcm_buffer` (`hal_microphone_waveform.cpp:15`) | 2,048 bytes | internal, static, shared with Music Eyes |
| Timer 50 ms | – | reads on the UI thread, blocking for up to 100 ms (limit of the driver) |
| Microphone | – | `listening_app_resources` (`core/lifecycle/watch_parts.cpp`) |

Size today: 5.5 KB code, 903 bytes internal for the app and 2,049 for the shared file. No task, no file, no radio.
The app does not set the gain; Music Eyes does (`ui_music_eyes.cpp:550-584`). Not sure whether its value stays for Mic afterwards.

## 4. Others that touch the same thing

- `listening_app_resources` takes the microphone "if free": while the desktop records, **Mic is refused** with "Microphone is in use by the web desktop." The user decided that a recording is worth more than opening Mic. Do not turn it into `for_apps`.
- While Mic is open the desktop recorder answers 503 "Close Mic on the watch to use it here".
- No web route of its own, no rule.

## 5. Description under the contract

- id `microphone`, name "Mic", summary, Media and icon as today, `TitledPage`, `listening_app_resources`, always available.
- Buffers: `{"microphone samples", 2,048, Internal}` (today internal; not sure whether the driver could read into PSRAM) and `{"waveform", 3,072 on boards with 4 tracks, less with 1, Large}`. The history can be a part of the second or a member.
- No stack needed if reading stays on the timer. Internal need is only the page.

## 6. Proposed split

| Part | Content |
|---|---|
| `domain/` | waveform: samples → pairs of minimum and maximum → history; loudness with smoothing; which microphones are on (at least one) |
| `application/` | very small: start, read, stop, state "running / could not start"; interface to the microphone |
| `infrastructure/` | nothing of its own if the microphone becomes a service |
| `ui/` | track widget (label, centre line, two lines), page for one or more tracks, buttons for T-Deck, error page |

- Theme by `ThemeListener` instead of comparing at each tick. Timer stops while the page is not visible only if this changes nothing to see.
- Points are read by LVGL while drawing: they must live as long as the lines.
- Missing service: microphone with samples and gain (see `group-radio.md`). Nothing missing in `ui_kit` for the watch; for T-Deck the toggle buttons.

## 7. Corner cases that need a test, and today's faults

Tests: silence, full scale, samples with a constant part; exactly 16 points per tick; the last microphone cannot be switched off; switching on clears the history; theme change while open; start fails (error in the shell's page, back works, nothing stays taken); reading fails after a while; closing right after opening; opened and closed 20 times.

Faults:
1. Start error without title and back, unreadable (above). With the contract the shell's page stays, so the way back is there by itself. The look of the error changes necessarily: see questions.
2. Failed start leaves the microphone half started.
3. A failure while running shows nothing.
4. Up to 100 ms of blocking on the UI thread when the microphone gives nothing (every 50 ms: the watch then feels stuck).

## 8. Baseline pictures

Only `mic-0.png`, which is the error: almost black. The logs end with "STUCK Mic: did not close, stopping here"; for that reason Mic is the last in the list of the screenshot tool on purpose. After the rewrite that special place in the list can go.
**There is no picture of the normal screen.** It needs either a simulated microphone (a 440 Hz tone exists in `web_tools_hw.cpp:485-558`) or a picture from the watch. A moving wave is never the same twice, so a comparison needs a tone that starts at the same sample, or one fixed frame.
