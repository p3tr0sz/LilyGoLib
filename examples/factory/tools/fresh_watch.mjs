// A simulator for one test, on a fresh card or on a given one: starts it, pairs, touches the screen, takes
// pictures.
import { execFileSync, spawn } from 'node:child_process';
import { closeSync, mkdirSync, mkdtempSync, openSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { connect } from 'node:net';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { encodePng } from './png_rgb.mjs';

const TOOLS = dirname(fileURLToPath(import.meta.url));
const TITLE_HEIGHT = 79;                               // shows the clock
const HOLD_MS = 4000, LIFTED_MS = 700;                 // five times what a hold needs, and what lifting the finger takes
const ENDING_MS = 100;                                 // from the last connection of a simulator that ends to its end

export const sleep = (ms) => new Promise((done) => setTimeout(done, ms));

// Pictures without their title bar. A row's rounded edge is drawn a shade differently once it was
// pressed: one step of RGB565 is no change.
export function looksLike(one, other) {
  for (let i = 0; i < one.length; i += 2) {
    const a = one.readUInt16LE(i), b = other.readUInt16LE(i);
    if (a === b) continue;
    if (Math.abs((a >> 11) - (b >> 11)) > 1 || Math.abs((a >> 5 & 63) - (b >> 5 & 63)) > 2
      || Math.abs((a & 31) - (b & 31)) > 1) return false;
  }
  return true;
}

export class Checks {
  failed = 0;

  check(name, ok, detail) {
    console.log(`  ${ok ? 'ok  ' : 'FAIL'} ${name}${ok ? '' : `: ${detail}`}`);
    if (!ok) this.failed++;
  }

  exit() {
    console.log(this.failed ? `\n${this.failed} checks failed` : '\nall checks passed');
    process.exit(this.failed ? 1 : 0);
  }
}

// Whoever has the port would answer instead of the simulator started here.
async function refuseIfTaken(port) {
  const answers = (host) => new Promise((done) => {
    const socket = connect({ port, host });
    socket.once('connect', () => { socket.destroy(); done(true); });
    socket.once('error', () => done(false));
  });
  if (await answers('127.0.0.1') || await answers('::1')) throw new Error(`port ${port} is taken: does another simulator run?`);
}

class Watch {
  #cookie = '';

  constructor(sim, port, pictures, printed) {
    this.sim = sim;
    this.printed = printed;
    this.base = `http://localhost:${port}`;
    this.pictures = pictures;
  }

  // The error of an answer that is not ok has its status; without any answer it has none.
  async call(method, path, body) {
    const answer = await fetch(this.base + path, {
      method, headers: { cookie: this.#cookie, 'content-type': 'application/json' }, body: body && JSON.stringify(body),
    }).catch(async (error) => {
      await sleep(ENDING_MS);
      throw new Error(`${method} ${path}: ${error.message} (${error.cause?.code}), ${this.#ended() ?? 'the simulator still runs'}`);
    });
    if (!answer.ok) throw Object.assign(new Error(`${method} ${path}: ${answer.status} ${await answer.text()}`), { status: answer.status });
    return answer;
  }

  // For a request that fetch() cannot make.
  cookie = () => this.#cookie;

  // null while it runs.
  #ended() {
    const { exitCode, signalCode } = this.sim;
    return exitCode === null && signalCode === null ? null : `the simulator ended (${signalCode ?? exitCode})`;
  }

  mustRun() {
    const ended = this.#ended();
    if (ended) throw new Error(ended);
  }

  async pair() {
    const pin = () => this.call('GET', '/api/_dev/pin');
    for (let i = 0; i < 100 && !(await pin().then(() => true, () => false)); i++) {
      this.mustRun();
      await sleep(300);
    }
    const answer = await this.call('POST', '/api/auth/pair', await (await pin()).json());
    this.#cookie = answer.headers.get('set-cookie').split(';')[0];
    this.mustRun();                                    // or something else answered
  }

  // What a desktop hears from now on: a list that grows by {t, d}, topic and data. The connection ends with the watch.
  async hearEvents() {
    const socket = new WebSocket(`${this.base.replace(/^http/, 'ws')}/api/events`, { headers: { cookie: this.#cookie } });
    const heard = [];
    socket.onmessage = ({ data }) => heard.push(JSON.parse(data));
    await new Promise((done, failed) => {
      socket.onopen = done;
      socket.onerror = () => failed(new Error('/api/events does not open'));
    });
    return heard;
  }

  resources = async () => (await this.call('GET', '/api/_dev/resources')).json();
  openApp = async () => (await this.resources()).app;
  launch = (name) => this.call('POST', '/api/_dev/launch', { name });
  wake = () => this.call('POST', '/api/input', { type: 'button', name: 'wake' });
  tap = (x, y) => this.call('POST', '/api/input', { type: 'tap', x, y });
  swipe = (x, y, x2, y2) => this.call('POST', '/api/input', { type: 'swipe', x, y, x2, y2 });   // about 350 ms

  // Goes to one place, rests there, then goes straight to where it is lifted.
  bentSwipe = ([x, y], [via_x, via_y], rest_ms, [x2, y2]) => this.call('POST', '/api/_dev/swipe', { x, y, via_x, via_y, rest_ms, x2, y2 });

  // As when a slow card or a radio keeps it busy: the simulator stands still, its clock does not.
  async standStill(ms) {
    this.sim.kill('SIGSTOP');
    await sleep(ms);
    this.sim.kill('SIGCONT');
  }

  // A finger that stays down for seconds, then is lifted. On a busy computer, whose simulator is slow, it stays longer
  // (web_screen.cpp), and seconds are enough even if only some of its time counts as holding.
  async hold(x, y) {
    await this.bentSwipe([x, y], [x, y], HOLD_MS, [x, y]);
    await sleep(HOLD_MS + LIFTED_MS);
  }

  async picture(name) {
    const answer = await this.call('GET', '/api/screen?format=rgb565');
    const width = +answer.headers.get('x-width'), height = +answer.headers.get('x-height');
    const pixels = Buffer.from(await answer.arrayBuffer());
    if (this.pictures) {
      mkdirSync(this.pictures, { recursive: true });
      writeFileSync(join(this.pictures, `${name.replace(/\W+/g, '-')}.png`), encodePng({ width, height, pixels }));
    }
    return pixels.subarray(TITLE_HEIGHT * width * 2);
  }
}

export function makeCard() {
  const card = mkdtempSync(join(tmpdir(), 'fresh_watch.'));
  execFileSync(join(TOOLS, 'make_test_card.sh'), [card]);
  return card;
}

// The card stays, so the next watch on it is the same one started again.
// pictures: a folder that gets every picture as a PNG, or null. watch.printed() is all that the simulator has written on
// its output since this start. environment: variables only for the simulator.
export async function withWatchOn(card, { program, port, pictures, environment = {} }, work) {
  await refuseIfTaken(port);
  const outputFile = join(card, 'printed.txt'), output = openSync(outputFile, 'w');
  const sim = spawn(resolve(program), [], {
    cwd: card, env: { ...process.env, ...environment, TWATCH_SIM_WEB_PORT: port }, stdio: ['ignore', output, 'ignore'],
  });
  closeSync(output);
  const ended = new Promise((done) => sim.once('exit', done));
  try {
    const watch = new Watch(sim, port, pictures && resolve(pictures), () => readFileSync(outputFile, 'utf8'));
    await watch.pair();
    return await work(watch);
  } finally {
    sim.kill('SIGKILL');
    await ended;
  }
}

export async function withFreshWatch(simulator, work) {
  const card = makeCard();
  try {
    return await withWatchOn(card, simulator, work);
  } finally {
    rmSync(card, { recursive: true, force: true });
  }
}
