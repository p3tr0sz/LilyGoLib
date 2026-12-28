# Rules for every agent of the app platform work

The coordinator is "main". Read first, in `docs/`: `app-platform-status.md` ("Rules for the work", "Now", "Known problems") and, in
`next-step-sd-apps-and-memory.md`, "Must-have: structure and code rules" and "The app contract".

- Look at git status and git diff of your worktree first. Uncommitted work there is your predecessor's: keep it.
- Work only in your worktree and your own temporary folder. Never touch dev, other worktrees or other sessions' files.
- No push, no flash, no reset of the watch, nothing on its serial port, no deleting of folders you did not make, no `rm -rf`.
- Below ~/Development/app-platform-build and /private/tmp use Bash for reading and writing, not Read, Edit or Write.
  Plain commands: no zsh flags in ${(...)}, no process substitution, no eval; several small ones rather than one long one.
- Runs that compile many tests: `lockf -k ~/Development/app-platform-build/checks.lock <command>`. Firmware and simulator
  builds only with ~/Development/app-platform-build/build.sh (it queues). No new build below 2.5 GB of free disk.
- Always give `--url` with a port of your own (`web_api_test.mjs`, `web_ui_test.mjs` and the others): never the port of another session.
- Clean up your own temporary folders with `rm -r` on the full path of a folder you made, never `rm -rf`.
- Stop every process you start.
- Commit messages: one line, no trailer, no model name. Commit in small steps, the connection can break again.
- Report with SendMessage to "main" about every 5 minutes, at most 5 lines: done, doing now, test and build results you
  have actually seen, problems, what is left. A decision that belongs to the user: report it, keep today's behaviour.
- Never use pkill, killall or kill with a name pattern: several agents run scripts of the same name. Note the number of each
  process you start and stop only that one.

## What the structure check wants from a unit

`tools/check_architecture.py` says with each finding what to do instead. Its two lists are in `examples/factory/tools/`:

- `architecture_root_files.txt`: the old root folder takes no new files. What connects a part at the start goes to `wiring/`. If a file can
  only be in the root, add one line in its place: name, spaces, reason. Its functions and its name still follow the rules.
- `architecture_exceptions.txt`: only lines go out, for what the unit deleted, moved or solved. A long file has its size there, and may not
  grow beyond it: put what is new into a file of its own. If a file got shorter, leave the size. The coordinator lowers all sizes after
  a merge with `tools/check_architecture.py --write-exceptions`, in a commit of its own.

## For reviewers: what no script checks

A script could only guess here, so a person looks at each of these in every change:

- **Widgets in a callback** are made in `ui_try_build()` or `SubPage::open()`. A callback that uses other C++ memory catches
  `std::bad_alloc` itself: nothing may be thrown through LVGL.
- **In the dark** nothing is drawn and no timer of the screen goes on (`PowerListener::screen_off()`); with the light it is up to date at once.
- **Order of members:** the timer that calls the object is its last member, so it stops first; a task comes behind what it uses.
- **Boolean parameters** that change what a function does: two functions or an `enum class` instead.
- **Inheritance** only for an interface, never to take over code of another screen.
- **What a test checks:** a result that a user or caller sees, and it fails without the change. The script only sees a file without any check.
- **Static objects** outside apps: one owner, and a reason to live as long as the watch.
- **Logic in `wiring/`:** a decision, a calculation or a text there has no test. It belongs to the part, which is handed what it decides on.
- **Ways around the include rule** that the script does not see: a variable of another file with `extern`, a function declared by hand in
  a header or without `extern` inside a function, a header that only passes another one on.
