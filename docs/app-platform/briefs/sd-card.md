# SD Card (earlier "SD Info"): inventory

Paths are relative to `examples/factory`. Read at commit 9d3868c. Nothing was built or run.

## 1. Files
- `ui_sdcard.cpp`, 569 lines: the whole app (`ui_sdcard_main`), under `#if !defined(EXCLUDE_SD_APPS)`.
- Description: `shell/old_apps/storage_apps.cpp:18-27`, available when `board_has_sd_storage()`.
- HAL, shared with others, all in `hal_interface.cpp`: size `:2886-2904`, mounted `:3575`, `hw_is_sd_insert` `:3589`,
  detect pin `:3597-3634`, default speed `:3636`, list of speeds `:3654-3676`, mount `:3678`, unmount `:3700`.
  Below it `src/LilyGoWatchUltra.cpp:584-615` (`installSD`, `uninstallSD`).

## 2. What a person notices (watch, `ui_sdcard.cpp:438-468`)
Card "Card Status":
- Row "Card" with the state: "Not mounted", "Mounted", "No card", "Mounting 4 MHz", "4 MHz failed", "Mount failed".
- Only when mounted: "Size" ("29.7 GB"), "Format" (always "SD Card"), "Bus speed" ("4 MHz").
- Button row "Mount" / "Mount card", only when not mounted.

Card "Speed Test", only when mounted:
- "Write" and "Read" ("812.3 KB/s"), hidden until a test has ended.
- "Test": "Not run", "Ready", "Testing...", "Done", "Memory error", "Open failed", "Read open failed".
- Button "Test speed".

How it behaves:
- Looks at the card at opening and then each second (`:207-273, 555`). Card out: "No card", rows hide,
  and the app unmounts it (`:218-227`). Mounted by somebody else: rows fill in by themselves (`:228-232`).
- Mount (`:275-332`): tries 4, 40, 25, 20, 10, 1 MHz one after another and writes each try into the row
  (`lv_refr_now`). **The watch does not react meanwhile.** No haptic.
  Without a card: "No card" and at once nothing else (`:280-289`).
- Speed test (`:334-423`): writes 256 KB in blocks of 4 KB to `/speed_test.bin` on the card, reads it back, deletes it.
  The watch does not react meanwhile. "Testing..." is the only sign; no loader.
- Back: closes at once. The card stays mounted. Nothing is saved, nothing goes on.

Texts that are set but not visible on the watch, because their card is hidden: "Insert SD card first" (`:287`),
"Try another card" (`:320`), "Mount card first!" (`:337`). They show if the card is mounted later (see faults).

Differences:
- Simulator: no code behind the HAL (`#ifdef ARDUINO`), so "Not mounted"; Mount walks 40, 25, 20, 10, 4, 1 MHz and ends
  "Mount failed". The web part of the simulator does have a card.
- Other boards (`:469-552`): coloured dot with "Inserted", "No Card", "Ready", "Unknown"; rows Mount, Size, Type, SPI;
  buttons "Mount", "Run Speed Test"; first letters are capitals ("Not Mounted", "Mount Failed").
- Boards with flash instead of a card (`USING_FATFS`): "Flash (FFat)", MB instead of GB.
- Neither: "Not Supported" (`:330`).

## 3. What it holds
- Static: about 17 widget pointers, `sd_mounted`, `sd_mounted_freq`, 5 flags for the log (`:20-56`).
- Timer 1 s (`:555`). Buffer 4096 bytes by `malloc` only during the test (`:352`).
- File `/speed_test.bin` on the card during the test. No tasks or callbacks.
- Works on the UI thread, with the board lock held (`factory.ino:261-286`).
- Log lines "[SD Info] ..." when something changes (`:58-77`).

## 4. Web and other apps
- `GET /api/sd`, `POST /api/sd/mount`, `POST /api/sd/unmount` (`web_core.cpp:1215-1226`), event `sd.changed` (`:711-719`).
- The web's own timer, each second on the UI thread, **mounts a card when it is put in** and unmounts when it is
  taken out, unless the person unmounted it on the web (`web_core.cpp:877-890`).
- The loop over the speeds exists three times: here, `web_transport_esp.cpp:391-432`, `ui_sd_manager.cpp:118-145` (Files).
- `hw_get_sd_size` is also used by Settings (`ui_sys.cpp:124, 984`), the IR player, the track logger.
- Simulator: `/api/_dev/sd` changes the web's card, not this app's.

## 5. Under the contract
- id `sd-card`, name "SD Card", category Tools, icon `img_sdcard`, frame TitledPage.
- `is_available`: `board_has_sd_storage` as today. No resources.
- Buffer: {"speed test", 4096}. Today `malloc`, so internal RAM or PSRAM as it comes; choose Internal to measure the
  same thing. With a declared buffer "Memory error" cannot happen any more.

## 6. Split
- domain: text of a speed ("4 MHz", "2.5 MHz", "400 kHz", "--"), KB/s from bytes and ms, state of the page
  (which rows show, which text) from {card in, mounted, size, speed}.
- application: mounting as steps (one speed per step), speed test as steps.
- infrastructure: calls the card service; test file.
- ui: `sd_card_screen` for the watch, a second one for other boards.
- web: nothing own; the routes stay in the web server and use the same service.

Missing: **`services/storage`**: card in, mounted, size, real speed, mount with progress, unmount, the test file. Used by
this app, Files, the web and Settings, so the loop over the speeds exists once. A loader exists in no ui_kit file.

## 7. Corner cases and faults of today
Tests: card in or out at opening; taken out while open, during a mount, during the test; put in while open; mounted by
the web while open; unmounted on the web while open; speed list with double and zero entries; full card; closing in
every state; 20 times.

Faults:
- "Bus speed" shows 4 MHz (the default) when the card was mounted by someone else, whatever its real speed (`:231, 293`).
- The result of `f.write` is ignored (`:376`): on a full card the test says "Done" with a wrong speed.
- 0 ms gives a division by zero (`:381, 400`), text "inf".
- If the file cannot be opened for reading, it stays on the card (`:386-391`).
- A person's own `/speed_test.bin` is overwritten and deleted.
- After "No card", putting a card in leaves "No card" until somebody mounts it; `:263-265` sets the text and nothing
  sets it back.
- After "Mount failed", a later mount by the web shows "Test: Try another card" next to "Mounted".
- After changing cards the results of the old card stay ("Write", "Read" are never hidden again).
- The app unmounts a card that others may have files open on (`:224, 284`).
- The unmounted card of the web: this page still offers "Mount card", and mounting here does not reset the web's flag.
- UI stands still during mount and test. The UI watchdog is 20 s (`hal_interface.h:1310`).
- "Free space" is promised by the summary and not shown.

Questions for the user:
1. Show the free space, or correct the summary?
2. Mount and speed test away from the UI thread, with a loader?
3. Show the real bus speed?

## 8. Baseline
- `sd-card-0.png`: "Card: Not mounted" and "Mount card". This is all the simulator can show without a tap.
- Not shown: every mounted state, the speed test, mounting, "Mount failed". A service with a card in the simulator
  changes this picture; keep "no card" as its first state, or agree on a new picture.
