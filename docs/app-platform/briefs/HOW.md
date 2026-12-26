# How to write the inventory of an app that will be rewritten

Read only: no edits in any worktree, no builds, no test runs, no simulator. The Mac is full. Write with Bash, only into this folder,
one file per app: <id>.md, at most 150 lines. Sources: /Users/piotrbartkiewicz/Development/LilyGoLib/.claude/worktrees/bridge-cse_01YN796fZYKMH4U94jWUabu3
(branch feat/app-platform), firmware in examples/factory. Read first, in docs/next-step-sd-apps-and-memory.md: "The app contract",
"Must-have: structure and code rules", "Buffers the old apps hold today"; and in docs/app-platform-status.md "Known problems"
and "Accepted changes to the look". apps/qr-code is the finished example.

Per app, each statement with file:line, and "not sure" where you are not:
1. Files and lines of code, and which part of shared files (hal_interface.cpp, ui_main.cpp, web_tool_*.cpp) belongs to it.
2. Every behaviour a person can notice: screens, sub-pages, buttons, back, texts, errors, limits, what is saved and where,
   what goes on in the background after closing, differences between boards (#if).
3. What it holds: static state, buffers with sizes, timers, tasks and stacks, files, radios and other hardware, callbacks.
4. Web routes and events that touch the same thing, and rules or other apps that use it.
5. Description under the contract: id, category, frame, resources, buffers, needed memory.
6. Proposed split into domain, application, infrastructure, ui, web. What is missing in the contract, ui_kit or services: name it.
7. Corner cases that need a test, and today's faults. Do not propose changing behaviour; list doubts as questions for the user.
8. Which baseline screenshots exist (~/Development/app-platform-build/baseline/screens) and what they do not show.
