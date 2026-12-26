# unit/lock-break, second review (of 1f2c661): what is left for the author, and older faults
Proof programs: ~/Development/app-platform-build/review-tests/lock-break/hang-proof
Author's 953abe3: 1270 runs, 0 hung. Still to do before the third review:
1. Header: requests stay refused until httpd_stop() has RETURNED (without it 54 of 240 runs hung). The comment "a later connection never becomes a WebSocket" names the reason: WebRequest refuses the late handshake, so IDF closes that socket directly, without a message in the queue.
2. L2: a test fails when the marker is sent once instead of repeated after the shutdown.
3. L3: the wiring in web_transport_esp.cpp has no test in the repo. Keep the proof program with the exact queue of 6 in the repo if it is small and needs no IDF copy; otherwise say so, it stays in review-tests/.
4. L4: docs/next-step-sd-apps-and-memory.md:467-468 "0.1 to 0.6 s": state the limit and the refusal too.
Older faults, NOT in this unit (coordinator lists them):
- A sleeping browser can hold the server 20 to 30 s, not "up to 10 s" (docs/web-api.md:480, web_event_outbox.h:24): lwIP reports a partly sent event as sent.
- web_transport_ws_close() (web_transport_esp.cpp:311) can lose its message when the queue is full: the old tab keeps one of 4 connections.
- Leftover close messages can close a new connection in the same slot (the page reconnects).
- handle_pair (web_core.cpp:397-421) answers while holding s_lock.
- wait_for() counts in the time of day: ui_job_queue.cpp:32, recallable_part.cpp:23, web_tool_recorder.cpp, sample app.
For the next LockBreak users (owners: hw_set_play_stop()):
1. Only on the UI thread while it holds the board lock; no second break inside the first.
2. Set the stop flag before the break.
3. Leave nothing half changed; read shared state again afterwards.
4. Hold no other mutex the task may need, also not while the break ends.
5. Keep the wait's own limit (300 ms) and check that the task really ended; free nothing while it runs.
6. UiJobWaitersLetGo if the task may wait for a UI job.
7. Other tasks that take the lock must not change LVGL or UI state.

Facts about lwIP on the watch for the known problems list (author, 2026-12-26, read only): netif_loop_output() in src/core/netif.c:1169,1190 ignores a failed tcpip_try_callback() (src/api/tcpip.c:357); trigger: the network task's box of 32 is full; seen by a person: pages load, live events stop, every stop is refused until a restart; if exactly the message of httpd_stop() is lost, the UI hangs. ESP-IDF 5.4 fixes it with reschedule_poll.
