// What a running simulator holds in malloc's memory and asked for itself, by the function that did, so that a test can
// see what is left behind. The blocks of the system stay out: the Mac's graphics driver keeps some more now and then.
// macOS only. LVGL's own memory is left out: sim_lvgl_use.c counts it.
import { execFileSync } from 'node:child_process';

// With sim_no_room.c, which stands in for malloc().
const ALLOCATORS = /\((libsystem_malloc|libc\+\+(abi|\.1)?|no_room)\.dylib\)/;
const OWN = /^\S+ \(program\) /;
const FOR_LVGL = / lv_(m|re)alloc_core \| /;    // sim_lvgl_memory.cpp
const STANDARD = /\) \S* ?std::/;             // a vector tells little, who has it does
const MOST_TEXT = 1 << 28;

// The environment a simulator needs for blocksOfProgram().
export const REMEMBER_STACKS = { MallocStackLogging: '1' };

// "2 calls for 672 bytes: 0x7ff8 (dyld) start | 0x1000 (program) main | ..." for each stack.
export function ownBlocks(report) {
  const found = {};
  for (const [, count, bytes, stack] of report.matchAll(/^(\d+) calls? for (\d+) bytes: (.*)$/gm)) {
    if (FOR_LVGL.test(stack)) continue;
    const frames = stack.split(' | ').filter((frame) => !ALLOCATORS.test(frame));
    if (!OWN.test(frames.at(-1) ?? '')) continue;
    const asked = frames.findLast((frame) => OWN.test(frame) && !STANDARD.test(frame)) ?? frames.at(-1);
    const one = `${asked.replace(OWN, '')}, ${bytes / count} bytes`;
    found[one] = (found[one] ?? 0) + +count;
  }
  return found;
}

// {"function, size": how many}
export function blocksOfProgram(pid) {
  const env = { ...process.env };
  for (const name of [...Object.keys(REMEMBER_STACKS), 'DYLD_INSERT_LIBRARIES']) delete env[name];
  const options = { encoding: 'utf8', maxBuffer: MOST_TEXT, env };
  return ownBlocks(execFileSync('malloc_history', [String(pid), '-allBySize'], options));
}
