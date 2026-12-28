# Unit sd-card: SD Card as an app on the contract, with services/storage/

Read `briefs/m5-common.md` first, then `docs/app-platform/briefs/sd-card.md` and `group-system.md`. Two steps, each reviewed for itself: tell main when step 1 is committed and checked.
1. **`services/storage/`:** one public header: card in, mounted, size, real speed, mount in steps (one speed per step, with progress), unmount, the speed test in steps. Domain and application without hardware and with host tests, `esp/`
   for the watch, `sim/` with a card that a test route can put in and take out. The loop over the speeds exists three times today (`ui_sdcard.cpp`, `web_transport_esp.cpp:391`, `ui_sd_manager.cpp:118`): afterwards once. Files, the web
   server and Settings go through the service and behave as before; the web's rule "mounts a card when it is put in, unless the person unmounted it" stays. Mind who may touch the bus: the board lock, the display and radio on the
   same SPI, and which thread. An unmount with files open is not made worse than today: say where it can happen.
2. **`apps/sd-card/`:** the page. `ui_sdcard.cpp` goes. Mount and speed test show a loader and the watch goes on reacting (the user wants a loader for every long operation); leaving the page during them is defined and tested.
   The bus speed shown is the real one. A result that was not measured is never shown as one: a full card, 0 ms, a failed read. The test never touches a file of the person (`/speed_test.bin` may be theirs) and leaves none.
   The free space stays out until the user has answered; the page is laid out so that a row can be added.
   Other boards get the watch's screen, if it works in their simulators with keys and encoder (decided by the user on 2026-12-26 for small apps).
Never write, format or delete on a real card; no watch is touched by you.
