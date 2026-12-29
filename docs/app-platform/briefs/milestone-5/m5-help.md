# Unit help: Help as an app on the contract, and a tap on Steps or Calories on the watch face

Read `briefs/m5-common.md` first, then `docs/app-platform/briefs/help.md` and `group-system.md`; `apps/steps/` is the smallest finished app and the model. Base: feat/app-platform at 32f299a.

## Part 1, its own commit: the corners of the watch face
Decided on 2026-12-29: a tap on the corner "Steps" or "Calories" opens the app `steps`, as the battery opens `power` (`face_value_app_id()` in `ui_watch_face.cpp`). With a test that taps both corners in the simulator,
and one that a corner without its app stays as it is today. A long press still changes the corner. `ui_watch_face.cpp` may not get longer than these lines need.

## Part 2: Help
- `apps/help/`: a TitledPage with one box for each app of `AppContext::installed`, in the order of the registry, with name and summary. `ui_help.cpp` goes, with its lines in `shell/old_apps/tool_apps.cpp`. It is the first app that uses
  `installed`; the contract text gets a sentence if one is missing.
- The page scrolls once, not a list inside a page.
- **Look and wrong summaries: main asks the user** (white boxes as today, or the dark cards of all other pages; may the summaries that promise what the app does not have be corrected). Until main tells you the answer, build it so that the look
  is one place in the code, with today's look, and list the wrong summaries as they are now, after Steps, Timer and SD Card changed, without changing them. "Free space" of SD Card becomes true with step 2 of `unit/m5-sd-card`.
- About 40 apps with three widgets each: memory refused at each allocation leaves a page that says so, or fewer boxes that are whole; never a crash. Look at what the page costs in LVGL's pool on the watch, before and after.
- The "before" pictures need a scroll inside the old list: the baseline has only its top.

**Decided by the user on 2026-12-29:** the dark cards of all other pages, following the theme; the wrong summaries are corrected. The order stays that of the registry.
