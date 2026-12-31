# When the watch has crashed

After a crash the next start writes what is known into `crashes/`, on the internal flash and on the card if there is one. The Files
app of the web desktop has it, under both.

| File | What it is | Limit |
|---|---|---|
| `crashes.log`, `crashes-previous.log` | a text for each crash | 32 KB together, the oldest go first |
| `dump-0007.bin` | the stacks of all tasks at that moment | the last 3, up to 64 KB each |

A dump holds pieces of memory, so also messages and passwords: do not put one on a public page.

## The text

- `last steps`: what the watch did, in ms before its last step. After a hung UI that one is `UI loop stopped`, 20 s after the UI
  last did anything: the step before it is where to look.
- `main loop`: what the loop was doing. `display` is all of LVGL, so also the pages and their timers.
- `task`: who crashed. After a hung UI that is `esp_timer`, which has only noticed it. Where the UI stands is in the dump, under
  `loopTask`.
- `build`: the first letters of the SHA-256 of the `firmware.elf`. Only that very file can say which lines the addresses are.

New steps are added with `crash_step()` (`services/crash_log/crash_log.h`): only for what is rare, as the last 16 are kept.

## Reading a dump

Keep the `firmware.elf` of each build that is flashed: `shasum -a 256 firmware.elf` begins with what `build` says.

    P=~/.platformio
    $P/penv/bin/python -m esp_coredump --chip esp32s3 info_corefile \
        --gdb $P/packages/tool-xtensa-esp-elf-gdb/bin/xtensa-esp32s3-elf-gdb \
        --core dump-0007.bin --core-format raw firmware.elf

## What it cannot tell

A watch that lost its power tells nothing, or only `BROWNOUT`. A dump that does not fit its 64 KB is not written; the text is
there all the same. If the watch crashes while it saves a dump, the next start throws that dump away.
