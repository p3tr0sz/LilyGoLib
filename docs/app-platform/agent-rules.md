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
