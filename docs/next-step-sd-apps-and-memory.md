# Next step: a small core, apps as packages, and memory we can track

Status: **steps 1 and 2 are done, step 3 is under way** (5 of 64 apps); see [`app-platform-status.md`](app-platform-status.md). Written 2026-12-25 from
reading `dev` at 4c3183e; numbers without a source are from that day.
Implement on a branch from `dev`: `master` does not contain the watch firmware. Firmware paths are relative
to `examples/factory/`. The target state is explained as a page in [`target-state.html`](target-state.html).
Separate plan, same period: [`next-step-ota-rollback.md`](next-step-ota-rollback.md).

**Decision, 2026-12-25:** follow the NucleoOS app and memory model. Behaviour only: its firmware is
non-commercial and its desktop AGPL, so no code, assets, file formats or names are copied.

**Order, a must:** memory tracking, then the app contract, then the apps rewritten one by one. Packages and the
rest follow. The rules in "Must-have: structure and code rules" apply to every change, whoever writes it.

**Scope now:** steps 1 to 5, then the store for web apps and rules. Step 6 (native apps) is postponed, so a
new app on the watch screen still needs a flash. The look of the watch and the desktop stays as it is. No SD
card is available at the moment: card work is done in the simulator, and its check on the watch stays open.

## Target

1. **A core in the firmware**, every new app as a package in `/sd/apps/<id>/`.
2. **One package format, several kinds of app**, installed, updated and removed the same way.
3. **Apps declare what they need**: memory, radios, permissions. The system provides it before the app opens
   and takes it back after it closes.
4. **A store**: a signed list of apps, browsed on the watch and in the desktop.
5. **Memory is visible**: a failed allocation, a leak or shrinking memory is recorded with the open app.

### What stays in the firmware

Clock and watch faces, launcher, settings, Wi-Fi and Bluetooth, power, files, monitor, web desktop server,
updates, the store itself, and the radio, NFC and security tools. The watch must work without a card, and
these need drivers that a package is not allowed to reach. NucleoOS draws the same line.

### Kinds of app

| `kind` | Runs | Counterpart in NucleoOS | Here |
|---|---|---|---|
| `web` | Browser desktop | `web`: 44 of its 46 app manifests | Step 4 |
| `native` | Watch screen, compiled C/C++ loaded from the card | Its native modules, installed from its store | Step 6, postponed |
| `rule` | Watch, no screen | None built | Engine exists; step 4 packages it |
| built in | Compiled into the firmware | `service` | As today |

There is no script kind. NucleoOS lists a script VM in its schema, but no app uses it. Berry stays
disconnected; it is the fallback if step 6 fails.

### Where the current apps land

Every app this watch can run is rewritten in step 3 into its own folder, `apps/<id>/`, one at a time. That is a source change:
it stays in the firmware or the desktop package as listed here, and looks the same to the user.

| Current apps | Now | Land in |
|---|---|---|
| **System:** Settings, WiFi, Power, Monitor, Files, SD Card, USB Disk, Help, Stopwatch, Timer, Alarm, Clock Tools, Authenticator, Terminal, Scripts, Automation | Firmware | Firmware, for good |
| **Radio and hardware:** NFC, NFC Card, LoRa Hub, LoRaWAN, Sub-G, NRF24, Walkie Talkie, GNSS, Track Log, Wardrive, Compass, sensors, BLE Scanner, BLE HID, BadUSB, Keyboard, Vibration, IR, WiFi Analyzer, WiFi Tools, Net Radio | Firmware | Firmware, for good. They declare their resources in step 2 |
| **Security tools:** WiFi Sniffer, Airspace, Sentinel, Presence, FIDO2 Key, Evil Portal, Deauth Flood, Beacon Spam | Firmware | Firmware, for good |
| **Could move:** QR Code and Display Test first; Player, Music Eyes, Recorder, Mic and Thermal once a module may use audio and sensors | Firmware | Firmware now. Optional native packages after step 6 |
| **Desktop apps:** all 29, from Files to Settings | `/sd/web/apps/`, part of the desktop package | Same place, built in, full access. Most control the watch directly, which the sandbox blocks |
| **Automation rules** | `/sd/automation/` | Same place. New ones may also come as packages |
| **New web apps** | Edit in `shell.js` and a new desktop package | `/sd/apps/<id>/` |
| **New watch-screen apps** | Firmware | Firmware until step 6, then `/sd/apps/<id>/` |

Names are those in the app descriptions; some apps exist only on other boards, and the list is not exhaustive.

## The UI stays the same

The work is behind the screens: memory, resources, packages. Launcher, app screens, gestures, themes and the
desktop's look do not change, with one exception, decided by the user on 2026-12-26: a small app gets the watch's
screen on every board ("A small app is small"), so on the T-Watch S3 and the pager its look may change. Only these are added:

| Where | Added |
|---|---|
| Monitor, watch and desktop | Memory graph, failures, per-app table |
| Launcher | Nothing new; the existing "Not enough memory" notice appears for more apps |
| Desktop launchpad | Icons of installed apps, in the same grid |
| Desktop | A permission question at first open, and "Open with" in Files |
| Later | The Store app, in the existing style |

**The UI is only partly isolated today.**

- The desktop is: it reaches the watch only through `/api/*`.
- The launcher is a good seam: every app is an `app_t` with setup, exit and `resources`, opened by
  `ui_launch_app()` and closed through `menu_show()`. Steps 1 and 2 fit there, mostly without touching screens.
- App screens are mixed. Most call the `hw_*` functions, but 28 of the 77 `ui_*.cpp` files include card,
  radio, Bluetooth or system libraries directly, and 16 allocate memory or start tasks themselves.

So the rewrite in step 3 touches every screen's code, but not its look. The guard is **screenshots before and
after**: the simulator serves the screen at `/api/screen`. Capture each app and its sub-pages before the change and
compare after. Fix the clock and sensor values first, or the images differ anyway. Any difference is either in
the table above or a bug. `web_ui_test.mjs` covers the desktop.

## The app contract

Three parts, each with one job. Some rules name something that does not exist yet: "Not built yet" below lists it.

| Part | Owns | Does not know |
|---|---|---|
| **Shell** (shared UI) | Launcher, search, status bar, back swipe, buttons, theme, opening and closing apps | What any single app does |
| **App description** | Id, name, category, icon, resources, how to create the screen | Widgets |
| **App screen** | The app's own widgets and flow, drawn with the shared theme and cards | The launcher, other apps, who opened it |

### Description: the app says who it is

Each app says this in one place: `apps/<id>/`, or `shell/old_apps/` as long as it is not rewritten. Before that, it
was spread over a `register_app()` call and three tables in `ui_main.cpp`, matched by display name, and a renamed app
lost its place in the saved order.

```cpp
struct AppContext {                              // what the shell gives the app when it opens
    const AppMemory &memory;                     // the buffers it declared
    AppCloser &closer;                           // to ask to be closed: closer.close()
    const AppRegistry &installed;                // the apps of this watch, for Help: to show, not to open
};

struct AppDescription {
    const char *id;                              // "ble-scan": permanent, never shown
    const char *name;                            // "BLE Scanner": may change
    const char *summary;                         // one line, for the list and Help
    AppCategory category;                        // from a fixed list; the shell picks colour and order
    const void *icon;                            // an LVGL image source
    AppInstance (*create)(const AppContext &);   // called only when the app opens
    AppFrame frame;                              // TitledPage: with a title bar; WholeScreen: without
    bool (*is_available)();                      // does this watch have the hardware?
    const app_resource_t *const *resources;      // radios and services, as today
    const AppBuffer *buffers;                    // working memory, given before opening
    size_t buffer_count, min_free_internal, min_largest_internal;
};
```

The headers in `core/app/` are the reference. `create()` takes a context, because declared buffers must reach the app
without static variables. `icon` is untyped and `lv_obj_t` only declared by name, because `core/` does not know LVGL.
`frame` exists for the adapter and for apps that fill the whole screen.

- Each app defines its own, next to its code. The registry only lists them.
- The id is used for the saved order, crash notes and opening by API: what is kept, or typed by a program. The log, the
  memory ledger and the list of failed allocations carry the name, because people read them as they are.
- For an installed package, the manifest is read into the same description. The launcher sees one list and does
  not care where an app came from. Resources are data, so they can be checked without running the app.
- Duplicate ids and a full registry are logged errors.

### Behaviour: several small interfaces

An app implements only what it uses. Adding an ability means adding an interface, not growing one.

```cpp
class AppScreen {                                // the only one every app has
public:
    virtual ~AppScreen() = default;              // everything the app made is gone after this
    virtual void build(lv_obj_t *root) = 0;
};
class BackHandler   { public: virtual bool handle_back() = 0;            protected: ~BackHandler() = default; };
class ThemeListener { public: virtual void theme_changed() = 0;          protected: ~ThemeListener() = default; };
class PowerListener { public: virtual void screen_off() = 0;
                              virtual void screen_on() = 0;              protected: ~PowerListener() = default; };

struct AppInstance {                             // what create() returns
    std::unique_ptr<AppScreen> screen;           // owns the app
    BackHandler   *back    = nullptr;            // point into the app, or stay empty
    ThemeListener *theme   = nullptr;
    PowerListener *power   = nullptr;
};
```

The build has no run-time type information, so the shell cannot ask an object what it supports. The app says so in
`AppInstance`. `create()` in the description returns this struct.

- **The shell owns gestures.** It recognises the back swipe, moves the page and calls `handle_back()`. `true`
  means handled inside, for example a mode that was left. Otherwise the shell closes the app. This is the same on a
  titled page and on the whole screen, and for the back key or encoder of a board without touch. An app never
  detects the swipe or calls `menu_show()`.
- Sliders, text fields and lists keep their own drags, by the rules already in `ui_kit/swipe_path.cpp`.
- **Theme:** apps use the shared colours, styles and cards. `ThemeListener` is only for what an app draws itself.
- **No shared behaviour in these classes** and no deeper inheritance. Common parts are components.
- The instance exists only while the app is open, so no state stays behind in static variables.
- **After the display timeout an app is dark, not asleep** (boards with the watch's screens): the backlight is off, and the next touch or
  button lights it and presses nothing. The app hears `screen_off()` when it is dark, and `screen_on()` before it is lit.
- **What has to be looked at stays lit:** its screen has a `ScreenStaysOn` (`services/display/display.h`) as a member, as QR Code does. It is
  counted: the timeout starts when the last one is gone. The desktop can switch it off all the same.
- **With a dark screen an app goes on.** Measuring, recording, scanning and sending continue. What only refreshes a picture stops in `screen_off()`
  and is brought up to date in `screen_on()`. An app without such a timer does not implement `PowerListener`.

**Buttons.** An app that wants them has a `ButtonHandler`, named in `AppInstance::buttons`:

```cpp
enum class AppButton : uint8_t { Power, Boot };                 // Boot: any button of the board but Power
enum class ButtonPress : uint8_t { Click, DoubleClick, LongPress };
class ButtonHandler { public: virtual bool handle_button(AppButton button, ButtonPress press) = 0; … };
```

- The shell takes button events from the hardware's thread (`services/buttons/`) and passes them on on the UI thread, in a round of the main loop that
  runs anyway: there is no timer for it. Two fast clicks are two clicks. Of more than 16 in one round the newest are dropped.
- An event from before the app was open, or while it closes, is not passed on. Nor is one while the display is dark: that press lights it.
- An app that is covered hears of no button. A cover is what fills the display over the app and takes every touch (ring page, power menu, low battery
  page, a message), and the clock page of a locked screen on every board. A toast is none. The same holds while the approval of a passkey waits
  for BOOT, which shows nothing. What was pressed meanwhile is dropped, also in the first half second after: a click is reported late (below), and may
  be what took the cover away. What the shell does with a press goes on under every cover: it lights the display and opens the power menu.
- A click is reported 300 ms after the press, once it can be no double click, and a long press when the button is lifted. If something else lights the
  display in between, a press made in the dark is one for the app. On the pager and the T-Deck BOOT takes the clock page away as soon as it is
  pressed; held for more than about 600 ms it is a long press for the app. Display Test, the only app with buttons so far, keeps the display lit and so
  never lies under the clock page. The repair stands under "Known problems" in `app-platform-status.md`.
- A long press of Power opens the power menu on the boards that have one (T-Watch Ultra, 2019, 2020 V3). No app hears of it, on any board.
- A board with several buttons reports them all as `Boot`. `false` means "not for this app", which has no effect so far: without an app
  these presses do nothing either.

**Ending the watch** (agreed on 2026-12-26, changed when it was built on 2026-12-30): an app that switches the watch off, restarts it or lets it sleep calls `watch_leaver().leave()`
of `services/power/power.h`. The shell (`shell/leaving_watch.*`) asks the person first when an update, a file transfer or a recording runs, then shows the last screen, saves the steps and acts. When something comes over the question (an alarm, the low battery, a menu, a message) or the display goes dark, that counts as "Cancel". So does a swipe back: past the middle of the display the question goes while the finger is still down. **The open app
is not closed first:** its own callback is still running, and a watch that is still on after all (the power chip refuses, or it could not sleep) shows it again as it was.
What an app keeps for its end is lost then: today the changes in Settings, which it saves in its back handler, and the closing tags of the GPX file of Track Log. So an app saves a change when it is made, and one that writes something which
must not be cut off holds a `PowerStaysOn` while it does, or a `WorkInProgress` if it goes on for longer than minutes.

### Closing an app: specification

Closing is **idempotent**: closing once or many times has the same result. Once a close has succeeded, every further
close does nothing until an app is opened again.

| State | A close request |
|---|---|
| Open | Accepted. The app closes once its own running code has returned |
| Closing (accepted, not finished) | Does nothing |
| No app open, also after a successful close | Does nothing: nothing destroyed, no resource given back, launcher not redrawn |
| Request not accepted (no memory for it, or not on the UI thread) | The app stays open and unchanged, a line is logged, and a later request works |

1. **Once per opening:** the page lets go of focus and touch, the app is destroyed, its page removed, its declared
   buffers freed, its resources given back and the launcher shown, in this order and exactly once, whichever way it
   closes: back, a button of the app, the shell, or a failed start. The buffers outlive the page, because a widget
   may draw from one. LVGL needs a little memory of its own to let go of a page and to delete it, and without it the
   watch restarts. So the shell holds 64 KB of PSRAM while an app is open, and frees it first of all when closing
   begins (`core/app/closing_reserve.h`). The limits: another task may take the freed block before LVGL does, and it
   helps only from the request to close on. An app that uses up all PSRAM while it is open still restarts the watch at
   the next redraw. The declared buffers do not help here, they are freed only after the page is gone.
2. **Never under its own code:** a request from a button, a timer, `build()` or `handle_back()` waits for the return.
   A request while the page lets go, or from the app's destructor, does nothing.
3. **Belongs to one opening:** a request left over from a closed app never closes the app opened after it, also when it
   is the same app.
4. **UI thread only:** the state is a plain variable. Other tasks post to the UI job queue. An atomic flag would not
   help, because LVGL may not be used from another thread anyway.
5. **What every app must do to close properly.** This is part of the app contract, and an app that breaks it is not
   merged:
   - Its destructor gives back everything it took: tasks, timers, files, radios, callbacks, memory. Nothing of the app
     runs or is called afterwards, and a late result is dropped.
   - It does not listen for `LV_EVENT_DELETE` or `LV_EVENT_ALL`: its page is deleted after it is destroyed, so such a
     callback would use a destroyed app. The structure check refuses both.
   - Its LVGL callbacks do not throw. LVGL is C: on the watch nothing can catch it there, and the firmware ends.
   - The destructor does not throw. Closing normally takes less than 0.5 s, and never more than 5 s, also when the hardware
     does not answer. The shell logs each closing over 0.5 s with the app's name.
   - It waits for its own tasks only through `services/background_task`. The UI thread holds the board lock while an app opens,
     answers or closes; a task that uses the card or the sound chip needs that lock too, so a plain wait in the destructor
     would run into its limit. `BackgroundTask` gives the lock back while it waits. All tasks of an app together get 4 s.
   - A task has the board lock for one short access at a time, and meanwhile touches neither LVGL nor an object of the app.
   - Work that cannot end in this time belongs to a service.
   - Stopping its own parts is idempotent: stopping what never started or has already stopped does nothing.
   - It closes properly from every state: just opened, half started, busy, on a sub-page, after an error.
   - Its own tasks may ask to close through the UI job queue, but never wait for it: closing waits for them.
   - Its sub-pages are `SubPage` objects (`ui_kit/sub_page.h`), members of its screen. It never keeps the content of
     a page it opened with `ui_push_page()`. They come after everything that their widgets and `left` use, best as the last
     members: they go first then, and the focus still moves while they go. Of two in one object, the one that opens over
     the other is declared after it: `SubPage list_; SubPage item_;` when `item_` opens over `list_`. The compiler does not
     see the wrong order; the simulator writes "SubPage: destroyed after the one it lay over" to the log.
   - The function `left` of a `SubPage` stops what the owner started for the page. It is called once for each page, also when
     the page could not be built to the end, so it does not rely on every widget being there. Not when the app closes.
   - A callback for `LV_EVENT_DEFOCUSED` opens no page, because `open()` and `close()` move the focus themselves. It may
     close one, or delete its widget. To open one it uses `lv_async_call()`.
   - A callback that builds widgets does it inside `SubPage::open()`, or `ui_try_build(parent, build)` for a part of a page. Both catch a refused
     allocation, remove what the build had added, and say "Not enough memory" to the person.
6. **Old apps** close at once through `menu_show()`, as before, because their callbacks go on using their page. The
   other rules, idempotence included, hold for them too.

Each row and each rule has a unit test. For rule 5 every rewritten app has its own tests, one per state above, and is
opened and closed 20 times: afterwards its tasks, timers and resources are gone, and free memory is back to where it
settled after the first rounds. For an app without a radio, task, file or other hardware of its own it is enough to do this with
`closes_properly<Screen>()` (`ui_kit/tests/lvgl/app_on_page.h`) in its `tests/lvgl/`. Every other app also gets a
simulator test of its own. `tools/app_leaks_test.mjs` opens and closes every app but Mic in the simulator anyway.

**Changing the contract:** add a small interface, with one app that needs it. Changing an existing one needs its
own commit, updates every user of it, and is never part of an app's rewrite.

Tests: every app has a unique id and name, a category and its icon, which several apps may share; an old order file
keeps its order; back closes a sub-page before the app; the adapter for old apps gives the same screenshots as before.

### What goes on while the app is closed

An app exists only while it is open. What runs, counts, rings or is asked for by the desktop without it belongs to a
**service**, also when only one app uses it: a running stopwatch, the alarms, a LoRaWAN join, a scan for the desktop.

- The service has the only object, behind a function such as `bluetooth_scanner()`, and the rules for it. The screen and the
  web routes are two clients of it. Neither owns it, and closing the app does not end it unless the app asks for that.
- A service whose work goes on after closing holds the radio or other part **itself**, and gives it back when the work has
  ended. Until then an app that wants the part is refused with the usual notice. The app of this service does not list
  the part among its own resources.
- What must appear over every app, such as a ringing alarm, is a page of the shell that asks the service (`shell/ring_page.*`).
- The shell asks `services/clock` when the watch has to wake up next.
- Who sets the time of day calls `time_of_day_was_set()`, and when a person did it by hand `person_set_the_time_of_day()` (`services/clock/clock.h`).

| What is kept | Where |
|---|---|
| Nothing after closing | In the app |
| Small choices until the restart, plain data up to 64 bytes | `services/kept_until_restart`, called from `application/`, or from the screen where there is none |
| A setting that survives a restart | Behind an interface of `application/` or of the service. The settings of today stay where they are (`settings.json`, `compass.json`, Preferences); names and form of what is stored do not change. A new one gets a file of its app or its service, `config/<id>.json`, with `hw_config_read()` and `hw_config_write()` (`hw_config.h`) in `infrastructure/` or `hal/`: `ble-scan.json` of BLE Scanner |
| Something that runs | The object of a service |

## Must-have: structure and code rules

These are requirements, not advice. A change that breaks one is not merged.

### Not built yet

State of 2026-12-27. The rules here and in "The app contract" name some parts that do not exist. What is not in this table
exists, and its rule holds now. Most of the parts come before the small apps of step 3; the unit that builds one removes its
row. The number is that of the change in [`contract-review.md`](app-platform/briefs/contract-review.md), section 5, which
describes the part.

| Missing | Until then |
|---|---|
| A `<context>.h` for `services/bluetooth/`, `wifi/` and `nfc/` that names their resource (3) | The check refuses their other headers in an app, so it takes a ready list with `extern`, as `ble_scan_app.cpp` does. Pauses, microphone, speaker and LoRa radio can be included now: `core/lifecycle/paused_services.h`, `watch_parts.h`. An app that needs one of these together with Bluetooth, Wi-Fi or NFC, and finds no ready list, is not rewritten before the public header exists |
| A `<context>.h` for `services/audio/` and `services/web_desktop/` | An app can include nothing of them. It pauses them with `core/lifecycle/paused_services.h` |
| `services/board_lock/` (3) | The header is `services/board/board_lock.h`; of the new code only services may include it |
| Opening another app by id | No app can, and none needs it. Not planned |
| The decisions of the low battery page in `services/power/` | `wiring/low_battery_wiring.cpp` makes them, against the rule of its folder: what keeps the watch on for now, when a warning is put off, what the page shows for each advice, when a dark display gets light. They go to `services/power/`, with tests; the file keeps only what connects |
| Launcher, navigation and status bar in `shell/` | They are in `ui_main.cpp`, `ui_app_list.cpp` and `ui_tools.cpp` |

**Callbacks and memory.** LVGL knows no exceptions, so a callback that makes widgets does it in `SubPage::open()` or
`ui_try_build()`: both ask first whether LVGL has the room, catch `std::bad_alloc`, remove what was half built and say so in a
toast. What is built again and again, such as a list that a timer redraws, goes through `ui_kit/repeated_build.h`: it says so once, not at every
redraw. The old rows go only when the new ones are there. A page that takes more than 64 KB of LVGL's memory, or a part that takes more than 32 KB, names its own room, as
`apps/monitor/ui/memory_page.cpp` does. Any other callback that uses C++ memory (`std::string`, `std::make_unique()`) catches
`std::bad_alloc` itself and calls `ui_say_no_memory()`. What is on a sub-page may point into the screen, but not into something
that `left` throws away: the page still slides out then, and is drawn.

**What in the rewritten apps is no example,** because it does not follow a rule yet:

- BLE Scanner: its list with `extern` is as the table says.
- QR Code's editor on the S3 and the pager keeps the old accent colour when the theme changes while it is open.
- BLE Scanner and QR Code have two looks each. A new app has one ("A small app is small").
- `apps/monitor/` is only the memory page of an app that is still old. It has no common namespace, and its owner is a static
  object in `ui_monitor.cpp`.

### Folders

```
examples/factory/
  core/                 contract, memory tracking, resource leases: no LVGL, no hardware
    app/                AppDescription, AppInstance, the small interfaces, registry
    memory/             probe, ledger, failure ring, history
    lifecycle/          resources, one owner for each part, pauses, jobs for the UI thread
    time/               clock, elapsed time, waits that do not jump
  shell/                launcher, navigation, status bar, notices, opening and closing apps
  ui_kit/               theme, cards, lists, loader: shared widgets with no app knowledge
  wiring/               one file for each part that the firmware starts: makes it, hands it what it needs, polls it
  services/<context>/   what several apps share: connectivity, radio, audio, storage, location, power, time
    <context>.h         the public interface, the only header others may include; also names the resource of its part
    esp/  sim/  hal/    watch version, simulator version, version for both on hal_interface.h
  apps/<id>/            one app, self-contained
    <id>_app.cpp        its AppDescription and create()
    domain/             rules and data of the app: plain C++, no LVGL, hardware, files or clock
    application/        what the user can do; the interfaces it needs from outside
    infrastructure/     those interfaces on esp and sim
    ui/                 screens and widgets
    web/                its /api routes, if it has any
    tests/              host tests and fakes
  apps/app_list.cpp     one line per app, nothing else
```

The folder is the id, and everything in it is in a namespace with that name, `-` written as `_`: `apps/ble-scan/`, `namespace ble_scan`. The id is
written once, in the description. An app that stores something gets its id from one constant in its own header, and the
description uses the same one: `apps/ble-scan/application/app_id.h`. One id cannot name its namespace: `alarm()` is a function of
`<unistd.h>`, so `apps/alarm/` has `namespace alarms` (`NAMES_OF_THE_C_LIBRARY` in `tools/architecture_app_contract.py`).

File names have the `_` too: `ble_scan_app.cpp`. Outside the namespace are only:

- in `<id>_app.cpp` the `AppDescription` and what it is made of: `create()`, `CODE`, `BUFFERS`
- what `web_tools.cpp` names, such as `web_tool_ble_scan`
- in `tests/no_screens.cpp` the stand-ins for functions of services, such as `bluetooth_scanner()`
- in the other files of `tests/` each `TEST()` and its helpers, those in a namespace without a name

**A small app is small.** Required are `<id>_app.cpp`, `ui/` with one screen, a test in `tests/lvgl/` that closes it from every state it
has, and `tests/no_screens.cpp`: empty stand-ins for the functions `<id>_app.cpp` calls, because the tests of the app
list link the description without LVGL and hardware. Everything else needs a reason:

| Folder | Only when |
|---|---|
| `domain/` | there is a rule or a text to calculate, not just to show |
| `application/` | there is a state that is more than its widgets, or the screen and the web use the same steps |
| `infrastructure/` | it needs something from outside that no service offers |
| `web/` | it has routes |

The test in `tests/lvgl/` runs with the real page, cards, rows, colours and styles of `ui_kit/`. It is the T-Watch Ultra unless
the test says `OnBoard` or `MadeFor` (`ui_kit/tests/lvgl/board_of_test.h`). A long text ends in dots there too, so a test
looks for it with `find_text()` or `whole_text()`, and a row's control is `ui_row_control()`. A function that is still
outside `ui_kit/` does not link. The agent of the app asks the coordinator for it, as for every change in `ui_kit/`.

One screen means the same one on every board: the watch's, if it works in the simulators of the T-Watch S3 and the pager. An
app gets a second look only when its brief names it.

Without `application/` the screen uses the public headers of services itself; `create()` hands it the service by reference, so a test can
give it another one. An app of about 100 lines should stay below 200 without its tests. When an app grows to more than twice
its old size, its report says why. The desktop side of an app stays in `web/apps/<id>/`, because it ships on the card.

The screen owns the app's other objects. What comes from outside is handed over in `create()` as a struct of references. The
timer that calls the app is its last member, so it stops first.

### Boundaries

The C++ library is open to all.

| Code in | May include | Never |
|---|---|---|
| `apps/<id>/<id>_app.cpp` | Everything of its own app, `core/`, public service headers, LVGL | `ui_kit/`, hardware libraries, the shell |
| `apps/<id>/domain` | Itself | Anything else |
| `apps/<id>/application` | Its domain, `core/`, public service headers | LVGL, hardware libraries |
| `apps/<id>/infrastructure` | Its application and domain, `core/`, public service headers, hardware libraries, `hal_interface.h` and `hw_config.h` until a service has their part | LVGL, its own `ui/` |
| `apps/<id>/ui` | Its application and domain, `ui_kit/`, `core/app`, `core/time`, LVGL; public service headers if the app has no `application/` | Hardware libraries, `web_*`, the shell |
| `apps/<id>/web` | Its application and domain, `core/`, public service headers, the web server's public headers `web_tools.h` and `web_server.h` | LVGL, its own `ui/` |
| `apps/<id>/tests/` | Its application and domain, `core/`, public service headers, `tools/`, the operating system | LVGL, its own `ui/`, hardware libraries |
| `apps/<id>/tests/lvgl/` | The same, its own `ui/`, and `ui_kit/`, which brings LVGL | Hardware libraries |
| `apps/app_list.*` | `core/app/` | The inside of any app |
| `services/` | `core/`, public headers of other services, hardware libraries | Any app, the shell, LVGL |
| `shell/` | `core/`, `ui_kit/`, services | The inside of any app |
| `ui_kit/` | `core/`, LVGL | Services, hardware libraries, the shell, any app |
| `wiring/` | `core/`, `shell/`, `ui_kit/`, LVGL, the old root folder, and every header of a service outside its `esp/`, `hal/` and `sim/`, also an inner one | Any app, hardware libraries |
| `core/` | Itself | Everything else |
| `tests/` of `services/`, `shell/`, `ui_kit/` and `core/` | `core/`, `services/`, `ui_kit/`, `shell/`, `tools/`, the operating system | Any app, hardware libraries |

- **`wiring/` only connects.** A part of `shell/`, `ui_kit/` or `services/` does not know who else is there: what it needs is handed to it, and the
  file of the part in `wiring/` does that. So nothing may be there that needs a test: no rule, no calculation, no widget and no style (the check
  refuses those two). Only the old root folder, where the firmware starts, includes `wiring/`; what `core/`, `services/`, `ui_kit/`, `shell/` or
  an app needs from there is one more thing to hand in. Objects that live as long as the watch may be static here.
- **An app never includes another app.** To open one, it asks the shell by id. Logic moves to a service only when a second
  app really needs it, or when it has to go on while the app is closed.
- **Each context has its own words.** A "scan" in Bluetooth and in Wi-Fi are different types; no shared `Scan`.
- The watch screen and the web routes of one app use the same `application/` code. Where they do different things with one
  part, they share the service that owns the part, so they cannot take it from each other.
- `apps/app_list.cpp` lists apps explicitly. No self-registration through global constructors: their order is
  undefined and the linker may drop them.
- An app writes its own list of resources in `<id>_app.cpp`, from the public headers of services:
  `static constexpr const app_resource_t *RESOURCES[] = { &bluetooth_resource, nullptr };`. It never declares one of another file with
  `extern`. What it pauses comes first.

### C++

- **C++17**, on the watch (since 2026-12-25, GCC 8.4) as in the host tests.
- Ownership is visible: `std::unique_ptr` or a value. No owning raw pointers, no `new` or `malloc` in app code outside
  `create()` and declared buffers.
- Everything taken is returned by a destructor: LVGL timers and objects, tasks, files, resources. The wrappers for this
  are in `core/` and `ui_kit/`; for those that do not exist yet see "Not built yet".
- Time comes from a `Clock` (`core/time/clock.h`) that is handed in. `domain/` and `application/` never read a clock. A timed wait uses
  `steady_wait()`: `wait_for()` of this compiler jumps when the time of the watch is set.
- A task is a `BackgroundTask` (`services/background_task/background_task.h`) with a name and a stack size. A `std::thread` gets
  2,048 bytes on the watch. Its work is an object that owns everything it uses: a task that does not end in time goes on after
  the app is gone. An example is `apps/sample/application/sample_work.*`.
- Objects in a declared buffer are made with `core/app/typed_buffer.h`, never by a cast.
- Allocation can fail: handle it and show it. Exceptions do not cross a callback, a task or the contract.
- `const` by default, `enum class`, no boolean parameter that changes what a function does, no macros for logic.
- No mutable global or static state in apps, in none of their folders, `web/` included.
- LVGL only on the UI thread. Other tasks post to the existing UI job queue.
- Avoid what is heavy here: `iostream`, `std::regex`, and deep templates.

### Size and clarity

- File: aim for 200 lines, at most 400. Function: aim for 30, at most 60. Generated data is exempt.
- One class or one clear purpose per file, named after it. No `utils`, `helpers`, `common` or `manager`.
- A comment says why, not what. Each app folder starts with a short comment on its purpose in `<id>_app.cpp`.

On 2026-12-26, 74 `.cpp` files are over 400 lines. The largest: `hal_interface.cpp` 5,906, `ui_lora_hub.cpp` 2,821,
`ui_ws2812.cpp` 2,432, `ui_tools.cpp` 2,043, `ui_main.cpp` 2,001.

### Automated unit tests

- Every `.cpp` in `core/`, `domain/` and `application/`, and all logic in `services/` that needs no hardware, has unit
  tests in the same commit series. They run on the computer with the address and undefined-behaviour sanitizers.
- **Corner cases are listed first**, in the unit's brief, and each has a test named after the behaviour. Consider for
  each unit, and test every case that applies:
  - nothing, one, exactly full, one too many; null, empty, longest and too long text; smallest and largest numbers
  - clock and counter overflow, time that jumps back, zero duration
  - memory refused, file missing, cut off, damaged or not writable, card removed halfway
  - resource busy or refused, start fails halfway, stop before start, start or stop twice
  - app closed while work is running, a late result after closing, opened again at once
  - data from an older version, unknown values, malformed input from the web or a radio
- A test checks results a user or caller can see, not private details. Time, random numbers, files and hardware are
  fakes, so a test never sleeps and gives the same result each time.
- A bug fix starts with a test that fails without the fix.
- `tools/run_checks.sh` runs all unit tests with one command and fails if one fails. A new test file is picked up without
  editing a list, and runs under the thread sanitizer too if it includes `<thread>` or is called `…_threads_test.cpp`, or if its app
  has a `BackgroundTask`; one in `tools/` that needs a simulator or a watch says so in a comment line, and is listed as not run.
  The structure check refuses a `.cpp` in `core/`, `domain/`, `application/` or a service (outside its `esp/`, `sim/` and
  `hal/`) without a test: `<name>.cpp` needs a `<name>_test.cpp` in the `tests/` folder of its part or app.
- What a unit test cannot cover (how a screen looks, real radios, a real card) is covered by the simulator tests or listed as
  an open check on the watch.

### Enforced by a check, not by memory

`tools/check_architecture.py` fails on a forbidden include, an app including another app, a file over the limit,
a hardware library outside `infrastructure/` and `services/`, or logic without a test. Of an app it also refuses a changeable
static object, a task, an LVGL timer or a list of resources of its own, a clock in `domain/` or `application/`, a file outside the
app's namespace, a folder that is not named as the id, and an app with a screen that no test closes
(`tools/architecture_app_contract.py`); everywhere a timed wait that follows the time of day. Since 2026-12-27 it also refuses a new file in the old root folder without a reason, a long old file
that grows, an include of an app's or a service's inside from the root, a function of another file declared by hand, a task outside
`services/background_task/`, a clock in the logic of a service, an include of `tests/` in production code, a test file that checks nothing, and a widget or a style in `wiring/`. What no script
can judge is a list for reviewers in [`agent-rules.md`](app-platform/agent-rules.md). Today's violations go into a
list that may only get shorter. It runs with the host tests, before every merge. `tools/run_app_tests.sh <id>` builds
one app's domain and application with fakes, without the rest of the firmware, and its screens with LVGL: **if an app
cannot be tested alone, it is not isolated.** It gets `core/` and the services without their hardware as a library, so it takes only what it uses.

### Work by subagents

- **One agent, one app.** It may change:
  - `apps/<id>/`, and delete the app's old files;
  - its lines in `shell/old_apps/<group>_apps.cpp`, `shell/tests/app_table.h`, `tools/architecture_exceptions.txt` (only fewer),
    `examples/factory/docs/testing-coverage-map.md` and `ui_define.h`;
  - its routes in `web_tools.cpp`, if it has any;
  - **a new service that its brief names**, in a commit before the app. It first only wraps today's functions, and other users stay as they are.
    A service that several apps wait for, such as `services/haptics/`, is not among these: it has a unit of its own, and
    their agents start after its merge.
- It works in its own worktree from the current state of the branch of this work, `feat/app-platform`, and has its own
  build folder. Two builds in one folder break each other.
- It does not change the contract, an existing service, `ui_kit/` or `core/`. If something is missing, it stops and reports what and why. The
  coordinator adds it in a separate commit.
- The shared lists make small conflicts. The coordinator solves them and merges one app at a time.
- Its brief contains: this section, the contract headers, the old file, the finished QRCode and BLE Scan as
  examples (what in them is no example is listed under "Not built yet"), the "before" screenshots, and the app's list of
  behaviours to keep.
- **Done means:** architecture check passes; unit tests cover the listed corner cases; the app closes properly by the closing specification; `twatch_ultra`,
  `emulator_watch_ultra`, `emulator_twatchs3` and `emulator_lora_pager` build (the last two find what only the Ultra
  has); screenshots match (for a small app that gets the watch's screen on other boards too, those of the Ultra); flash and
  static RAM before and after are reported; files and lines, old and new, are reported; old code is deleted.
- A second agent, which did not write it, reviews against this section. The coordinator reads the change, merges one
  app at a time and reruns the full tests.
- No agent flashes the watch, pushes or commits to `dev`. One-line commit messages, one app per commit series.

## Working without an SD card

The simulator already has a card: the folder `sim_sd/` in `LilyGoLib-PlatformIO` is `/sd`, and `sim_flash/` is
`/flash`. `TWATCH_SIM_SD` points it at another folder. `POST /api/_dev/sd {"present": false}` pulls the card
out, `true` puts it back. The mock device (`tools/web_mock_device.mjs`) has the same switch.

To add:

1. **Test cards.** A script that builds a fresh card folder per test run: desktop installed, plus packages that
   are good, have a broken manifest, a wrong id, an unknown kind, a too-new firmware version, or `..` in a path.
   Do not test on the everyday `sim_sd/`: it is shared with normal simulator use.
2. **Failures.** Extend `/api/_dev/sd` in the simulator and the mock with card full, read error after N bytes,
   write error, and slow reads. Pull the card while an app is open, loading or saving.
3. **Fake memory.** The simulator always reports 40 KB free and 20 KB largest, so it cannot show a leak. Add
   `POST /api/_dev/memory` to set the figures and to simulate a failed allocation. This tests the ledger, the
   graph and the warnings, not the watch's real use.

| Work | Simulator | Watch without a card | Needs a real card |
|---|---|---|---|
| 1. Memory tracking | Logic and Monitor app | Real numbers, soak test, `GET /api/memory` | Numbers with the desktop open |
| 2. Contract and declared resources | Logic and screenshots | Yes | Apps that use the card |
| 3. Rewrite app by app | Logic, screenshots | Yes | Apps that use the card |
| 4. Packages and web apps | All of it, in real browsers | No: the desktop is on the card, so only the rescue page is served | Speed, memory and removal while in use |
| 5. Open with | All of it | No | Large files |

A folder on a Mac does not behave like a FAT card: speed, name case, long names, and a bus shared with other
parts all differ. **A step that needs the card counts as "done in the simulator" until its watch check passes.**

## Where we are

| Area | Today |
|---|---|
| Desktop | Served from `/sd/web`: launchpad, dock, windows, search, notifications, 29 apps |
| App list | Hard-coded `APPS` in `web/js/shell.js`. A new app needs no firmware flash if the watch already has the API it uses, but it does need an edit there and a new desktop package |
| App rights | Every app is a module inside the desktop page, with the full API |
| Files | Previews images, audio and text; "Edit" always opens Notepad. No other app can be chosen |
| Memory | `core/lifecycle/ram_watch` logs free and largest at open and close. `/api/monitor` shows current values, boot steps and some stacks. No failed-allocation record, history or per-app totals. The log keeps 200 lines in RAM |

Internal RAM, measured on the watch 2026-12-24 (KB). The largest block decides whether Bluetooth, Wi-Fi or
a task stack can start:

| State | Free | Largest block |
|---|---:|---:|
| Wi-Fi paused | 93 | 74 |
| Wi-Fi joined | 71 | 59 |
| Bluetooth running | 57 | 45 |
| Web desktop on | 55 | 43 |

## Step 1: memory tracking

Preparation, before anything else: C++17 on the watch, `tools/check_architecture.py` with today's exceptions,
and "before" screenshots of every app the simulator can open. New code goes to `core/memory/`.

First, because without it we cannot tell whether later steps make memory worse.

1. **Failed allocations.** Register `heap_caps_register_failed_alloc_callback()` early in `setup()`. Record
   size, capabilities, function, task and uptime in a fixed ring of 16. The callback runs inside the failing
   task, so it must not allocate, log or take a lock. `loop()` drains the ring, adds the open app and the
   current free/largest, and writes the log line. Some callers try internal RAM and then fall back, so not
   every entry is a fault. Check that a plain `malloc()` failure reaches the callback in this IDF version.
2. **Per-app totals.** New `core/memory/ram_ledger.{h,cpp}`, fed by `ram_watch`: opens, refusals, last and worst
   change in free, last and worst change in the largest block. Wi-Fi may still be coming back when an app
   closes, so take a second sample once it has settled and count that one.
3. **History.** One sample a minute for 24 hours, in PSRAM (about 17 KB). It is lost on restart. Failures
   are also written to a small file in `/flash` (two files of 16 KB, in turn), so they survive a restart
   without a card.
4. **Show it.** `GET /api/memory`, and in the Monitor app a graph, a list of failures and a table of apps
   sorted by worst change. Notify once when the largest block falls below the level Bluetooth needs.
5. **Soak test.** A script opens and closes each app 20 times on the watch and compares the ledger. The
   simulator cannot answer this: it does not have the watch's memory. It needs a way to launch apps over
   the API in a measuring build.

Done when a forced failure shows size, task and app; a deliberate 1 KB leak shows in the ledger; and one
full soak run is written down as the baseline.

## Step 2: the app contract and declared resources

Most of this extends `core/lifecycle/`, which already takes and returns radios for an app. Start with
the contract:

- description, `AppInstance`, the small interfaces and the registry in `core/app/`;
- an adapter that wraps today's `app_t`, so every old app keeps working until its turn in step 3;
- an id for every app, and one conversion of the saved order from name hashes to ids. An unknown entry goes last;
- the `lifecycle/` folder moved in a commit of its own, with no other change: the pure blocks to
  `core/lifecycle/`, what needs the watch to `services/`. `web_link_gate.cpp`, `pause_messages.cpp` and
  `ui_resource_notice.cpp` need the web server or the old UI and stay beside those until they move.

Then the resource rules:

1. **Declared buffers** (built: `core/app/app_buffers.h`). An app lists its working buffers with a short name, size
   and memory type, at most 8. The shell allocates them before `create()`, all or none, filled with zeros, and frees
   them after the page is gone. `Internal` can be used for DMA; `Large` is PSRAM and never falls back to internal
   RAM. If one does not fit, the app does not open and says which: "Not enough memory for the picture (150 KB
   needed)." An app's large buffers no longer sit in static memory while it is closed. Old apps keep theirs until
   they are rewritten; the list is in step 3.
2. **Declared need** (built: `core/app/open_app_memory.h`). An app states the free and largest internal block it
   needs; 0 is not checked. What to declare: the stacks of the app's own tasks and its `Internal` buffers. The sum is
   `min_free_internal`, the largest one `min_largest_internal`. An app with neither leaves both at 0. Nobody guesses a margin:
   a higher number comes only from a measurement on the watch, with the date beside it. Only RAM that DMA reaches counts, as
   for its buffers, so the number in a refusal may be up to 8 KB below the Monitor's.
   The order is: resources taken, need checked, reserve for closing taken, buffers
   allocated, room for the page asked for, app created. The need is checked after the resources, because they decide
   what is left: Bluetooth takes RAM, and pausing Wi-Fi frees some. So Recorder refused for its memory has already
   ended a recording of the web desktop, which is saved; accepted on 2026-12-25. A refusal at any point gives
   everything back and uses the same notice as a resource error. A refused buffer or reserve is a real failed allocation, so the failures
   list has it with the app's name, size and kind; an unmet need or a page without room only counts as a refusal. A
   mistake in a declaration (no name, 0 bytes, too large) is found by a test over the app list; at run time such an
   app does not open.
   **Room for the page:** LVGL restarts the watch when it gets no memory for a widget. So the shell asks once, for
   every app, old ones too, whether PSRAM still has 64 KB in one piece. Ordinary pages take 5 to 60 KB until they are
   open (measured in the simulator, 2026-12-25). It is a question and no promise: another task may take the memory
   right after it. An app that needs far more for its widgets, or needs it later, asks for itself: Music Eyes takes
   140 KB after it has opened, the Monitor's memory page up to 192 KB.
3. **Exclusive mode.** An app names the services to pause while it is open: web desktop, Wi-Fi, audio,
   background scans. They restart in a fixed order when it closes. Pausing Wi-Fi for Bluetooth already works
   this way; make it general. Say so on the desktop before its connection drops.

   *Built first: the web server can be stopped while it works.* The UI task holds the board lock while an app opens, and
   `httpd_stop()` waits for the server's task without a limit. A download that needs the lock for its next piece never
   got it, so both waited until the watch restarted itself after 20 s (`hw_ui_watchdog_start()`). This was read in the
   code and never seen on a watch; the simulator, which now has a real board lock, hangs the same way without the fix.
   How to try it on the watch: start a download of 20 MB from the desktop and open BLE Scanner. It has to open within
   about 1 s, and the download breaks off. The log, on the serial line and in `/api/logs`, says how long each part of
   the stop took and which limits it reached, for example: "[web] the server stopped after 440 ms: requests 0,
   answer 300 (limit), sockets 4, queue 2, mDNS 9, httpd_stop 125".

   - Requests get 0.3 s to end by themselves, then their sockets are shut down and they get 0.7 s more. If one still
     runs, the app is refused with "The web desktop is busy. Try again.", and the desktop goes on. The requests that
     were cut do not come back: the browser sees a broken connection.
   - The server's task can also stand in a connection without a request: an event for a browser that sleeps (by the
     code 20 to 30 s for each), a request that arrives byte by byte. Its queue holds six messages, and IDF loses the
     seventh without a word, even the one to stop. So `web_transport_stop()` first gives an answer on its way 0.3 s, then shuts down every
     socket, waits until those are closed, and then until the queue is empty (`web_server_stop.h`). The order matters:
     to close a WebSocket that was shut down, IDF's server sends itself a message in every round until it is closed, and
     that can fill the queue again. Tried with IDF's own server (4.4.7) on the Mac: without this it still stood
     there after 45 s, with it the stop takes 0.1 to 0.6 s. That program is not in the repository, because it needs seven
     of IDF's source files; the host tests use a small server that behaves like it.
   - No request is answered between the shutdown and the end of `httpd_stop()`. The handshake of a WebSocket that comes
     late would fill the queue again: without this, 54 of 240 tries hung.
   - Each of the two waits after the shutdown ends after 0.5 s. Nothing known makes them last that long. If it happens,
     `httpd_stop()` is not called, because it could wait for ever: the server runs on, takes new connections and sends
     events again, and the stop is refused with "The web desktop does not stop. Try again." So the UI waits for the server
     for 2.3 s at most, 1 s of it for the requests. All limits are in `web_stop_times.h`. When the server has let go,
     mDNS and `httpd_stop()` come on top. They have no limit. `httpd_stop()` has nothing left to wait for by then; how
     long mDNS takes was never measured. The log shows both.
   - When a Bluetooth app opens, or one that pauses the web desktop, the server stops before Wi-Fi goes down, so it can
     still refuse, for a request and for its own task: the app does not open, a notice says why, and what was paused before
     comes back. Only the browsers have lost their connections; they connect again by themselves.
   - The server's messages carry pointers into the server, so one that arrives after a stop must not reach the next
     server. Every start takes another control port, 32770 to 32785 (`web_control_port.h`). Tried on the Mac with messages
     held back for 1.2 s: on the same port the next server used freed memory, on another one it did not notice them. By
     the code of the watch's lwIP none can come so late; that was read, not measured.
   - A firmware upload is never cut off. The app is refused before anything has changed: "A firmware update is being
     written. Try again when it is done."
   - The UI task gives the board lock back while it waits for another task, and only then: for the web server's, for the
     player's when audio pauses or a sound has to end, and for scans in the background. So this rule holds for every other
     task: with the board lock it touches the card, the flash or the codec, never LVGL or the state of the UI task.
     `services/board/board_lock.h` says so too.
   - The same rules hold when the user switches the web desktop off and when it switches itself off after its idle time.
     Refused, the switch goes back on with a notice, or the server tries again after another idle time. When nobody wants
     Wi-Fi any more, nobody can refuse: Wi-Fi goes off, and the server runs on without it.

   *What does not come back is tried again.* Wi-Fi that did not start after a pause, for lack of memory for example,
   stayed off until the next switch. Now the main loop tries again every 5 s, and stops when it runs, when nobody
   wants it any more, or at the next pause. `/api/logs` has one line for the failure and one for the return.

   *Background scans* (`services/background_scans/`) are the scans of the desktop, its channel list, the target list of
   Deauth Flood, Sentinel and Wardrive. Each asks before it starts, and looks every 100 ms whether it has to end, a
   Bluetooth scan also while it waits for its turn. The task that scans ends its own scan; the UI task only waits, for
   half a second at most, and then the app is refused: "A scan for the web desktop is running. Try again." What the scan
   had heard so far is dropped, and the desktop keeps its last result. Two limits:

   - A Bluetooth chip that does not answer takes about 3 s to end a scan, so the app is refused then and can be opened
     once the scan has ended. How long Bluetooth takes to shut down on the watch after a scan was never measured. The
     pause waits for that too: at more than about 400 ms the first try is refused.
   - Wardrive, Deauth Flood and Sentinel scan through the same worker when they are open on the watch. If they paused the
     background scans they would stop their own, so they must not declare it as it is.

   *Audio* means sound. It is no running service but a task that comes with a sound and goes after 10 s of silence, so a
   pause takes the speaker, ends what plays, refuses new sounds and waits until the task with its 16 KB stack is gone,
   also 20 ms when none runs, as it may be on its way out.
   Nothing plays on by itself afterwards. Recordings of the desktop go on: a recording is worth more, as decided on
   2026-12-25. Alarms only vibrate, so they are not affected.

   *Web desktop* means its connection: the server with its task, mDNS and the watch's own access point. Tools, automation
   rules, the PIN and the paired browsers stay, and Wi-Fi stays for the app. *Wi-Fi* takes the desktop with it. Both
   pauses ask first (a Wi-Fi tool holds the radio, for example Evil Portal, whose page needs the server; a firmware
   update is written), then tell the desktop
   (`system.desktop.pausing`, `system.wifi.pausing`), end its requests, stop its server, which can still refuse, and
   only then turn anything else off. A server that does
   not start again afterwards leaves Wi-Fi up and is tried again every 5 s. The page says which app is open and is back
   within about 5 s after it has closed (`web/js/link.js`, `web/js/api.js`).

   *How an app asks for it* (`core/lifecycle/paused_services.h`): as the first entry of its list of resources.

       static constexpr PausedServices quiet(Service::WebDesktop | Service::BackgroundScans);
       const app_resource_t *const scanner_app_resources[] = { &quiet.while_open, &bluetooth_resource, NULL };

   No app can include `bluetooth_resource` yet, so a list like this one waits for the public header ("Not built yet").

   The order is fixed: scans, audio, web desktop, Wi-Fi, and back in reverse, because each uses only those after it. All
   questions come before the first pause. When one refuses, the app does not open and what was paused comes back. Wi-Fi
   goes off and on between two such apps, as it does between two Bluetooth apps. `paused_services_problem()` finds a list
   that pauses what the app uses itself, or a pause that is not first; the API test asks it about every app of the
   simulator, because only a whole firmware has all the lists.

   *Which apps use it.* WiFi and WiFi Analyzer pause the background scans (`wifi_list_app_resources`), decided by the user
   on 2026-12-26: the driver runs one scan at a time and keeps one result, so a scan for the desktop could take the app's
   list away. An app opened during such a scan ends it first and then scans itself. Wardrive does not, although it was
   meant to: its own scan is a background scan, so it would pause itself and log nothing. Not decided, to suggest:

   | Apps | Pause | Why |
   |---|---|---|
   | BLE Scanner, BLE HID | background scans | a desktop scan and the app share one scanner of the Bluetooth stack |
   | Wardrive, Deauth Flood, Sentinel | background scans, once their own scans are told from those of the desktop | the same radio |
   | NES, LoRaWAN, Recorder | web desktop, for its memory | only if numbers from the watch show the need |
4. **Solo boot.** Pausing services frees memory but does not join up the free pieces. For an app that still
   lacks a large enough block, restart straight into it with only what it needs, then restart back on exit.
   Keep the request in RTC memory and use it once, so a crash returns to the normal watch. This is a deliberate
   restart: it must confirm a pending firmware image first (see the rollback plan). Build it only if step 1
   shows an app that needs it: a restart on a watch interrupts tracking, alarms and Bluetooth.
5. **One owner per shared part** (built: `core/lifecycle/one_owner_part.h`, `core/lifecycle/watch_parts.h`). Microphone, speaker,
   LoRa radio and NFC have one owner at a time, an open app or the web desktop; Wi-Fi and Bluetooth, which several use
   at once, keep their gate and their counter. An app declares its parts in its resources and holds them until it
   closes. It cannot be asked to let go. The desktop can, before the app is built; if it does not let go within the
   limit, the app is refused: "Microphone is in use by the web desktop." The other way round the desktop answers
   `503 busy`: "Close Recorder on the watch to use it here".

   | Part | Apps | What the desktop does when one opens |
   |---|---|---|
   | Microphone | Recorder, Walkie Talkie | Its recording ends and is saved. The app waits for the microphone, not for the card: one read, 1 s at most |
   | Microphone, if free | Mic, Music Eyes, FM Radio | It goes on recording, and the app is refused |
   | Speaker | Recorder, Walkie Talkie, FM Radio, Player, Net Radio, I2S Test, NES | Its music stops, 0.3 s at most |
   | LoRa radio | LoRa Hub, LoRaWAN, Sub-G | It leaves the radio in standby at the default settings |

   Decided by the user on 2026-12-25: a recording is worth more than opening Mic or Music Eyes, which only show what
   they hear. So those two take the microphone only if it is free; FM Radio uses it for a picture too and does the same.

   What else is different from before:

   - Recorder, Player, Net Radio and Walkie Talkie really stop the desktop's music. It used to go on under the app.
   - The desktop leaves the LoRa radio before the app opens. It used to do so up to a second later, and then set
     the radio back to its default frequency under the app.
   - Opening an app can take up to 1 s longer while the desktop records or plays, normally a few hundredths.
   - An app that is refused for its memory has already ended the recording or the music (item 2, the order of opening).

   Not covered, on purpose. Short sounds (Presence, GNSS, LED Strip, the start of the watch) claim nothing. Recordings of
   the desktop still end for Player and Net Radio, which hold no microphone, and its LoRa still rests while Walkie Talkie
   is open, which talks over ESP-NOW: these are the last lists of app names in `web_tool_recorder.cpp` and
   `web_tool_lora.cpp`. On the pager and the T-Deck microphone and speaker are one chip; they stay two parts.

Done when every app that uses a radio, audio or a large buffer declares it, and the soak test shows no app
that keeps internal RAM after closing.

## Step 3: rewrite app by app

Each app moves to `apps/<id>/` under the must-have rules, and its old file is deleted. The watch works after every
merge, so this can pause at any point.

1. **Two pilots, by hand and in order.** QRCode is the simplest. BLE Scan has a radio, a task, sub-pages and web routes.
   Then review the contract once with what they taught, before any agent copies the pattern.
2. **Small apps:** Stopwatch, Timer, Alarm, Compass, Vibration, Help, SD Info, DisplayTest, Power, sensors.
3. **Recorder, Mic, LoRaWAN, LoRa Hub.** They declare their parts since step 2. They come before the other large ones,
   because they are the likeliest memory problems.
4. **Connected apps:** WiFi, WiFi Analyzer, WiFi Tools, BLE HID, Net Radio, Player, NFC, GNSS, Track Log, Wardrive.
5. **Security tools**, now together in `ui_nucleo_tools.cpp` and the `web_tool_*` files: one folder each.
6. **System apps:** Settings, File Manager, Monitor, Terminal, Scripts, Automation, Authenticator.
7. **Other boards' apps:** IR, LED Strip, NRF24, Sub-G and similar. We have no such hardware here, so they stay
   on the adapter until someone can test them. The `tlora_pager` build must keep compiling after each group.

If step 1 shows a clear culprit, that app goes first after the pilots. Up to three agents work at once, only on apps
that share no service still being written.

The big shared files shrink along the way: an app's part of `hal_interface.cpp` gets a service, which at first only wraps
it, and `ui_main.cpp` becomes the shell. Nobody splits them in one go.

For each app: list today's behaviour, capture screenshots, write the tests, move the logic, move the screen,
move the web routes, delete the old file, run the soak test on the watch for that group.

Done when only the other boards' apps use the adapter and the exceptions list holds nothing but their files.

### Buffers the old apps hold today

What each rewrite turns into declared buffers, or into memory of a service where the work goes on while the app is
closed. Files are in `examples/factory/`; sizes in bytes, from the watch
firmware's object files and the sources on 2026-12-25. Small ones (under about 250 bytes) are left out. "Fallback"
means that internal RAM is used when PSRAM is full, which a declared buffer never does.

**In static internal RAM, also while the app is closed:**

| App | Where | Bytes |
|---|---|---|
| FIDO2 Key | `fido2_core.cpp:122` `s_state`, `:123` `s_load_scratch`, `:1031` `s_hid_req`; `fido2_crypto.cpp:20` `s_entropy` | 6,892 + 6,892 + 2,048 + 640 |
| Presence | `web_tool_presence.cpp:492` `s_csi_queue`, `:107` `s_csi_history` | 1,152 + 960 |
| BadUSB | `ui_bad_usb.cpp:44` `scripts`, `:46` `dropdown_options` | 2,304 + 768 |
| WiFi Sniffer | `web_tool_sniffer.cpp:59` `s_aps`, `:68` `s_hs` | 1,536 + 888 |
| Mic, Music Eyes | `hal_microphone_waveform.cpp:15` `s_pcm_buffer` (shared) | 2,048 |
| NRF24 (pager only) | `ui_nrf24.cpp:62` `nrf24_names` | 1,536 |
| Microphone in the desktop | `web_tools_hw.cpp:507` `raw` | 1,280 |
| Deauth Flood | `ui_nucleo_tools.cpp:781` `deauth_options` | 1,024 |
| Mic | `ui_microphone.cpp:31` `wave_history` | 768 |
| Automation | `web_tool_automation.cpp:242` `s_ring`; runs without the app too | 768 |
| LoRa Hub | `ui_lora_hub.cpp:169` `profiles`, `:208` `recv_buf` | 528 + 256 |
| WiFi Analyzer | `ui_wifi_analyzer.cpp:62` `curve_points` | 640 |
| Heart rate (MAX30102) | `ui_max30102.cpp:57`, `:58` raw histories | 320 + 320 |
| I2C Scanner | `ui_i2c_scanner.cpp:29` `scan_buf` | 512 |
| NFC Card | `ui_nfc_emulation.cpp:65` `replay_url`, `:66` `replay_text` | 256 + 256 |
| Evil Portal | `web_tool_evilportal.cpp:253` `s_verify_capture` | 488 |
| Keyboard | `ui_keyboard.cpp:35` `history_lines` | 392 |
| Clock Tools | `ui_clock_tools.cpp:71` `timezone_options` | 384 |

**In PSRAM, taken at the start and never freed** (`psram_static.h`):

| App | Where | Bytes |
|---|---|---|
| WiFi Sniffer | `web_tool_sniffer.cpp:78` `s_queue` | 18,240 |
| Presence | `web_tool_presence.cpp:54` peers, `:58` history; `ui_nucleo_tools.cpp:330` a copy for the screen | 3,584 + 5,600 + 9,224 |
| Beacon Spam | `web_tool_beaconspam.cpp:45` `s_campaign`, `:62` `s_custom_ssids` | 5,632 + 2,112 |
| Evil Portal | `web_tool_evilportal.cpp:220` `s_karma_probes` | 7,168 |
| Sentinel | `web_tool_sentinel.cpp:43` `s_devices`; `ui_nucleo_tools.cpp:270` a copy for the screen | 3,264 + 3,288 |
| NFC | `ui_nfc.cpp:202` `captured_result` | 4,712 |
| Airspace | `web_tool_airspace.cpp:41` `s_air_buf` | 4,608 |
| Mic | `ui_microphone.cpp:29` `wave_points` | 3,072 |
| GNSS | `ui_gnss.cpp:88` `gnss_param` | about 1,740 |
| NFC Card | `ui_nfc_emulation.cpp:75` `capture_names` | 1,536 |
| Deauth Flood | `web_tool_deauthflood.cpp:53` campaign | 1,632 |

**Taken while the app is open:**

| App | Where | Bytes and kind |
|---|---|---|
| Recorder | `ui_recorder.cpp:268` `s_wav_buf` | about 160,000, PSRAM |
| Player, Net Radio | `hal_interface.cpp:1376` network buffer, `:1402` local files | 8 to 128 KB and 2 to 16 KB, by what fits; PSRAM first |
| Thermal | `ui_thermal.cpp:118` to `:123` picture, frame and calibration | 38,400 + 3,072 + about 3,300 and the calibration table, PSRAM, fallback |
| SI4735 Radio | `ui_si4735_radio_wf.cpp:49` waterfall | 30,400, PSRAM, fallback |
| NES (only with its library) | `ui_nes.cpp:225` ROM list, `:293` two picture strips | 10,496, and by screen width; PSRAM, fallback |
| Terminal, Scripts | `ui_terminal.cpp:25`, `ui_script.cpp:29` log text | grows to 8,192 each, stays after closing |
| Track Log | `ui_track_logger.cpp:96`, `:97` points | 7,200 + 1,440, PSRAM, fallback |
| Files | `ui_sd_manager.cpp:89` list, `:817` text viewer | 3,584 + 4,096, PSRAM, fallback |
| SD Card | `apps/sd-card/sd_card_app.cpp` speed test | 4,096, internal, declared |
| I2S test | `ui_i2s_test.cpp:220` | 2,048, PSRAM, fallback |
| Walkie Talkie | `ui_walkie.cpp:1208` sound queues | 1,280, internal |
| Wardrive | `web_tool_wardrive.cpp:47` `s_obs` | grows to 512 entries |
| IR | recorded signals in the player, recorder and universal remote | by length |

Task stacks are internal RAM too, but the system takes them, so they count in `min_free_internal` and
`min_largest_internal` and not as buffers: FIDO2 Key 10,240, LoRaWAN 8,192, NES 8,192 + 4,096, BadUSB 6,144, Heart rate
4,096, Recorder and Walkie Talkie 2 × 4,096.

## Step 4: packages, starting with browser apps

### Folder

```
/sd/apps/calculator/
  manifest.json
  index.html
  icon.svg
/sd/data/apps/calculator/     the app's own saved data
```

`/sd/apps` is outside `/sd/web` on purpose: a desktop update replaces the whole of `/sd/web`.

```json
{
  "id": "calculator",
  "title": "Calculator",
  "version": "1.0.0",
  "kind": "web",
  "min_firmware": "1.0.0",
  "api": 1,
  "entry": "index.html",
  "icon": "icon.svg",
  "caps": [],
  "permissions": ["storage"],
  "opens": [{ "ext": "csv", "action": "view" }]
}
```

- `id`: `[a-z0-9-]`, 1 to 32 characters, equal to the folder name. A built-in app wins over the same id.
- `caps`: what the watch must have, as for built-in apps today.
- `kind`: `web`, `native` or `rule`. An unknown kind is listed as "needs newer firmware", not hidden.
- `min_firmware`: older firmware refuses the package with that reason.
- `permissions`: what the app asks the user for. `opens`: file types it handles, to view, edit or play.
- A native package adds `abi` and `ram`; a rule package holds its rules and is off until the user turns it on.

Packages are read from `/sd/apps` and, for small ones that must work without a card, `/flash/apps` (internal
storage is about 3.9 MB and shared). NucleoOS uses the card only.

### Firmware

- `GET /api/apps` (paired only) scans `/sd/apps` when the desktop asks, not at boot. Limits: 64 apps, 4 KB per
  manifest. A bad manifest is listed with its reason and does not hide the others.
- `GET /x/<id>/<file>` serves the app's files, confined to that folder. These requests carry no session, so
  the files are readable without pairing, like the desktop's own files. No secrets in an app folder.
- Every response under `/x/` carries this header, so the page is sandboxed even when opened directly:

  ```
  Content-Security-Policy: sandbox allow-scripts; default-src 'none'; script-src 'self' 'unsafe-inline';
    style-src 'self' 'unsafe-inline'; img-src 'self' data: blob:; media-src blob:; font-src 'self';
    connect-src 'none'; form-action 'none'; base-uri 'none'; frame-ancestors 'self'
  ```

- Mirror both routes in `tools/web_mock_device.mjs` and document them in `docs/web-api.md`.

### Desktop

- Merge `/api/apps` into the launchpad, search and dock. Built-in apps stay as they are.
- Open an installed app in `<iframe sandbox="allow-scripts">`. **Never add `allow-same-origin`:** the app
  would then share the desktop's session and could call everything.
- Add `frame-src 'self'` to the desktop's own policy, so an app cannot navigate its frame to another site
  and carry data out in the address.
- The app talks to the desktop over a `MessageChannel`. The desktop checks each call against the allowed
  permissions, calls the watch itself and returns the result.
- App scripts must be classic scripts: module files are blocked from a sandboxed page without extra headers.

### Permissions, first version

| Permission | Gives |
|---|---|
| `storage` | Read and write in `/sd/data/apps/<id>/`, with a size limit |
| `files.open` | Contents of a file the user opened with this app; no paths, no listing |
| `files.save` | Save through a dialog where the user picks the place |
| `notify` | A desktop notification with the app's name on it |
| `device` | Battery, time, theme |

NucleoOS declares permissions but enforces only part of them; here the bridge enforces all of them.
Asked once at first open, and again when a new version asks for more. Never offered: terminal, scripts,
settings, firmware update, authenticator, security key, radio and Wi-Fi attack tools, or raw API calls.

The watch serves the event connection and three requests at once, so the bridge allows one request at a
time per app and limits its size.

### Close this at the same time

`GET /api/files/content` serves `.html` and `.svg` with their real type and no sandbox. Opened in its own
tab, such a file runs with the desktop's session. Send `Content-Security-Policy: sandbox` with those types.
Found by reading the code, not tried.

### Tests

An app can be added, opened, updated and removed; a bad manifest does not break the list; `..` is refused;
an app without a permission is refused; from inside an app, a direct `/api/*` call, reading the desktop's
page and navigating to another site all fail. Test the last three in Chrome, Safari and Firefox.

Done when a calculator copied to the card appears after a reload, works, and passes those checks: first
in the simulator, then on the watch with a card. Compare free and largest with step 1's baseline.

## Step 5: open with

- One list of file types from built-in apps and from `opens`. Files gets "Open with" and a remembered default.
- One app can ask for another by action and file ("view this photo") without knowing which app answers.
- **Photo viewer** and **media player** are built-in apps, not installed ones: they stream large files from
  the watch, which a sandboxed app cannot do. An installed app receives the whole file, up to a limit.

## Step 6: native apps on the watch screen (postponed)

Not needed for steps 1 to 5, and the store can start without it.

A compiled module in the package, loaded when opened, one at a time. It appears in the watch's launcher like any
other app. The November no-go was about saving flash (about 175 KB movable). The goal is now adding apps without
flashing, which that evaluation named as the reason to reopen it.

What exists on `feat/native-apps-spike`: an interface header, a linker script and a sample module that compiles.
Nothing has been loaded or run.

1. **Prove it first.** Load the sample on the watch: a label, a button, a timer, a file read. Two places for
   the code:

   | Place | For | Against |
   |---|---|---|
   | PSRAM | No partition change, no flash wear; the watch has 8 MB | Mapping it as code needs low-level calls in this IDF version |
   | Flash partition, 256 KB | What NucleoOS does; supported mapping call | Repartitioning needs one USB flash and takes space from internal storage, which is erased |

   Try PSRAM first. NucleoOS could not: its board has none.
2. **Interface.** The module gets one table of functions and pointers it cannot look inside. It never sees LVGL's
   own types, so an LVGL update does not break installed apps. The table only grows; a module that needs a newer
   one is refused. No raw radio, sockets, firmware update, settings storage or task creation in the table.
3. **Closing safely.** The hardest part. Every callback, timer and object a module created must be gone before
   its code is unloaded, or the watch jumps into missing code. The firmware records them and removes them itself.
4. **Checks before running.** Signature, file structure, every import and address, interface level, declared RAM.
5. **Signed only.** A native module runs with the firmware's full rights: the table limits an honest app, not a
   hostile one. Only modules signed with a key built into the firmware run. The private key stays off the
   repository. Unsigned modules run only in a development build.
6. **Memory.** The module's data goes to PSRAM. Its internal RAM is declared and checked as in step 2.

Stop and use Berry instead if the sample cannot be opened and closed 100 times with no internal RAM lost and
no crash. Berry costs about 133 KB of flash; app slots are 6 MB and the last build is about 4 MB.

Done when one real app, copied to the card, opens from the launcher, passes that test and survives a firmware
update.

## Step 7: store

Starts with web apps and rules. The points about native modules apply once step 6 exists.

- **Catalog:** a signed list with a serial number that may not go backwards, so an old list cannot be replayed.
- **Install:** download to a temporary folder, check every file against the signed list, then swap the folder in.
  A failed install leaves the old version working. Native modules are checked again at every load.
- **Two front ends, one engine:** a Store app on the watch and one in the desktop. Both show size, version and
  permissions before installing. Removing an app asks whether to delete its data.
- **Without the store:** a `web` or `rule` package copied by hand still works, marked as unsigned.
- **Decide first:** where the catalog is hosted, who may publish, and who keeps the signing key.

## Step 8: fill it

New web packages: calculator, tasks, calendar, contacts, paint, unit converter, games. Window resizing and wallpaper
belong here too. Before adding mail, chat or other online apps, decide how they reach the internet: the
sandbox blocks it.

Moving existing apps out of the firmware comes last and is optional: about 28 KB of small apps qualify. If
one moves:

- first release the store, and only in a later release remove the app;
- its icon stays and offers to install it;
- saved data keeps its place.

## Where we differ from the reference

| Point | NucleoOS | Here | Why |
|---|---|---|---|
| Native code | Flash region | PSRAM first | The watch has PSRAM |
| Drawing interface | Shares its graphics classes | Hidden behind a function table | LVGL's internals change between versions |
| Permissions | Partly enforced | Fully enforced for `web` | An app on the card would otherwise control the watch |
| Solo boot | Common | Last resort | A watch keeps time, alarms and tracking running |
| Rule packages | None | Yes | The engine is already built |

## Rules for all steps

- Simulator and mock tests first; every step also needs a run on the watch before it counts as fully done.
- The must-have rules apply to every step, including packages, store and desktop code where they fit.
- No visible change outside the table in "The UI stays the same" and the exception above it.
- No step may lower the largest free block with the desktop on (43 KB) without a written reason.
- When this lands on `dev`, note the new decision in `docs/eval-loadable-native-apps.md` and the web roadmap.
