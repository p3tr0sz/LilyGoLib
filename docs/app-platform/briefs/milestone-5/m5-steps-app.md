# Unit steps-app: a small app "Steps"

Asked for by the user on 2026-12-28: small. Read `briefs/m5-common.md` first, then `services/steps/` and `apps/stopwatch/`. No old app to replace.
What a person gets, on the T-Watch Ultra only (the board with the counter):
- Page "Steps": today's number large, and below it the last seven days as seven bars with the short name of the day and the number; today is the last one. A day nobody counted shows "--", not 0. The bars share one scale, the
  highest day is full; long numbers fit. It is up to date within a second or two while it is open and lit.
- If counting is switched off: a line that says so and a button "Count steps" that switches it on, with the same service call as the watch face uses. If that was not saved: the message Settings gives.
- No goal, no calories, no reset, no graph over months, no route for the desktop.
How:
- `services/steps/` keeps two days today (`KeptDays`: today and one other). It has to keep the last seven: a small class of its own, with the rules of `step_days.h` for a clock that is set back or forth, midnight and steps that are
  read late, and host tests of them. `steps.json` of today is read once and nothing of it is lost; firmware that goes back to the older version must not count wrongly from the new file: say what happens there. Not more
  writing than today. `StepCounter` gets one new question, for example `last_days()`.
- `apps/steps/`: id `steps`, name "Steps", category as Stopwatch or Sensor, whichever fits the list better (say why). A new icon in the style and format of the others, drawn by a small script or by hand, no foreign picture.
- The count goes on as before with the app closed; nothing about battery changes.
Pictures: seven full days, only today, counting off, very large numbers, in both themes.
