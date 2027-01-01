# Handoff: Mesh app (2026-12-30, brought up to date on 2026-12-31)

The Mesh app makes the watch a Meshtastic node. It is **in `dev` since 2026-12-31** (`5648a126`), as the first version that works. What it does, the
protocol, its limits and what to check on the watch are in [mesh-roadmap.md](mesh-roadmap.md).

## State

- All checks passed on `5648a126`: tests, simulator scenes, web tests, and the firmware of the T-Watch Ultra (flash 75.6 %), the T-Watch S3 (48.5 %) and
  the T-LoRa-Pager (54.4 %). Of the screenshots two differ from the run before, and both are explained: Help lists Mesh, and Presence had one picture
  less while it scrolled, as already on 2026-12-27.
- On the real watch, with a second node: texts and names both ways, confirmations, and a message that woke the sleeping watch.
- The review of `4340290f` and `ce37049d` found nothing serious. Its 3 medium and 5 small findings are fixed in `c77ae85b`; that commit was not
  reviewed again.

## Still open

1. `c77ae85b` was never on the real watch. It changed how a touch or a button wakes the watch while "Keep listening" is on (`sleepWithRadio()`),
   and that has no automatic test. To try with the build of `feat/watch-ui-comfort`, which is rebased onto `dev` with Mesh: let the watch
   sleep, then touch it, press the button, and send it a message.
2. The battery with "Keep listening" on. The user tests that.
3. The other points of "To check on the watch" in the roadmap.
4. Steps 0 and 1 were only tried in the simulator. Step 1 cut the sleep with the radio into a class, so point 1 is to be tried with it. On the watch: a message that comes in the dark is new, and no more once its channel was open.

## Next

[next-step-mesh-phone-pairing.md](next-step-mesh-phone-pairing.md). Step 0 is built: the messages are behind a list of channels, and the watch knows
which are new. Step 1 is built too (2027-01-01): one node for everybody, and the five weak spots of the code. Next is step 2, the phone protocol over TCP in
the simulator. Its six decisions are agreed.

## Good to know

- Meshtastic sources are GPLv3: values and formats only, no code and no `.proto`.
- The checks before a merge: `merge_checks.sh` in `~/Development/app-platform-build`, about 2 hours. `compare_shots` ends with 1 also when all is well: look
  at the list. A laptop that sleeps stops the run, and one on battery with the lid closed sleeps.
- A firmware build leaves `examples/factory/factory.ino.cpp` when it is broken off. Delete it before anything else is built or committed.
- No build with less than 2.5 GB of free disk.
- Other worktrees belong to other sessions.
