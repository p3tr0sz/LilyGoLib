# Unit power: Power as an app on the contract

The last unit of milestone 5. Read `briefs/m5-common.md`, `docs/app-platform/briefs/power.md` (inventory, read at 9d3868c: check what has changed since),
`group-system.md`, `contract-review.md` section 7, and "Known problems" in `docs/app-platform-status.md` (press and hold, low battery, pager encoder).

**Decided by the user on 2026-12-29:**
1. Sleep needs a hold as Power off and Restart do; a short tap shows the hint. In the app and in the power menu.
2. Before Power off, Restart and Sleep the watch warns when an update, a file transfer or a recording runs: it says what still runs, and the person goes on anyway or cancels.
   In the app and in the power menu. Not for the low battery, which cannot wait.

**Decided by the coordinator:**
3. One piece of code "leave the watch" for the app, the power menu and the low battery: warning (not for the low battery), last screen, delay, action. It belongs to the shell or a service,
   not to the app; the app only asks for it. It never deletes the page of the app inside the app's own callback.
4. The open app is not closed first, as today. What must be saved is saved as today (`step_counter().save_now()` before every end that a person chooses, and what else is there).
5. Sleep from the menu gets the same last screen as from the app ("Entering deep sleep...").
6. `services/power`: kind of power-off, USB, shut down, sleep, restart. In the simulator it notes the action, so that tests can check it. If the simulator should live on after it is
   your proposal; what `tools/last_screen_test.mjs`, `hold_rows_test.mjs` and `steps_saved_at_the_end_test.mjs` rely on stays true.
7. What runs (update, transfer, recording): look first at what `wiring/low_battery_wiring.cpp` already asks, and use one source for both. Pay attention to a job that ends while the warning is open, and to
   one that begins between the warning and the action.
8. `hold_to_confirm()` without memory must fail to the safe side: no plain tap powers off, restarts or sleeps. A row whose page is hidden or covered while it is held does not act.
9. Ship mode (pager), deep sleep only, and the page of the other boards keep their texts; there a tap acts at once today: under decision 1 they need a hold too where the board has touch or an encoder that can
   hold. Say in the plan what that means for each board.
10. Rows keep their places on the Ultra (y=110, 210, 310: `hold_rows_test.mjs`).

**Order:** A. A plan of at most two pages to "main": files, layers, who owns what, the warning's words and look, the cases of 7, tests, what a person sees differently. No product code before the answer.
B. The code in small commits: first the shared piece with the power menu and the low battery on it, then the app. C. Pictures of the warning and the page to "main". D. Independent review, repairs, end checks.

Never try power off or ship mode on the real watch; only the coordinator touches it, with the user beside it.
