// What a test can do to a simulator from outside, without a hook in the firmware: move its clock on, so that a day of
// memory samples takes a minute (sim_clock.c), take away the room for one piece of work (sim_no_room.c), and see what
// LVGL holds (sim_lvgl_use.c). Clock and sensors stand still otherwise (sim_still.c). macOS only.
import { execFileSync } from 'node:child_process';
import { mkdtempSync, readFileSync, renameSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { sleep } from './fresh_watch.mjs';

const TOOLS = dirname(fileURLToPath(import.meta.url));
const LVGL_TOLD_MS = 400;                     // told every 100 ms
const ONE_LOOP_MS = 25;                       // the simulator looks at the clock about every 5 ms

export class SimulatorFaults {
  #ahead = 0;
  #folder = mkdtempSync(join(tmpdir(), 'simulator_faults.'));

  // Every simulator that withFreshWatch() starts from now on has them.
  constructor() {
    process.env.DYLD_INSERT_LIBRARIES = ['clock', 'still', 'no_room', 'lvgl_use'].map((name) => this.#build(name)).join(':');
    process.env.SIM_CLOCK_FILE = join(this.#folder, 'ahead_ms');
    process.env.SIM_NO_ROOM_FILE = join(this.#folder, 'refused_bytes');
    process.env.SIM_LVGL_USE_FILE = join(this.#folder, 'lvgl_use');
  }

  #build(name) {
    const library = join(this.#folder, `${name}.dylib`);
    execFileSync('cc', ['-dynamiclib', '-undefined', 'dynamic_lookup', `-DSIM_${name.toUpperCase()}_LIBRARY`,
      '-o', library, join(TOOLS, `sim_${name}.c`)]);
    return library;
  }

  #write(path, value) {
    writeFileSync(`${path}.new`, String(value));
    renameSync(`${path}.new`, path);          // never half written
  }

  async moveClock(ms) {
    this.#write(process.env.SIM_CLOCK_FILE, this.#ahead += ms);
    await sleep(ONE_LOOP_MS);
  }

  refuseBlocksOf(bytes) { this.#write(process.env.SIM_NO_ROOM_FILE, bytes); }
  refuseNothing() { this.refuseBlocksOf(0); }

  // {bytes, blocks, timers} that LVGL holds now.
  async lvglUse() {
    await sleep(LVGL_TOLD_MS);
    const [bytes, blocks, timers] = readFileSync(process.env.SIM_LVGL_USE_FILE, 'utf8').trim().split(/\s+/).map(Number);
    return { bytes, blocks, timers };
  }

  end() {
    for (const name of ['DYLD_INSERT_LIBRARIES', 'SIM_CLOCK_FILE', 'SIM_NO_ROOM_FILE', 'SIM_LVGL_USE_FILE']) delete process.env[name];
    rmSync(this.#folder, { recursive: true, force: true });
  }
}
