// Google Chrome without a window, for one test: starts it on a profile of its own, opens one page, sends that page
// commands of the DevTools protocol, and stops it. A Chrome that does not start, does not answer or ends is an error
// after a while, so a test never waits for it for ever.
import { spawn } from 'node:child_process';
import { existsSync, mkdtempSync, readFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

const PROGRAM = ['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome', '/usr/bin/google-chrome', '/usr/bin/chromium']
  .find((path) => existsSync(path));
const STARTS_MS = 30000;
const ANSWERS_MS = 60000;              // a command may wait for something in the page, or for a busy watch
const ENDS_MS = 3000;                  // when it is asked to; then it is killed

const sleep = (ms) => new Promise((done) => setTimeout(done, ms));

// Waits for `event`, but no longer than that.
async function atMost(ms, event) {
  let timer;
  await Promise.race([event, new Promise((done) => { timer = setTimeout(done, ms); })]);
  clearTimeout(timer);
}

// Nothing more will come from this Chrome: whoever tries again and again has to stop.
export class ChromeIsGone extends Error {}

export class HeadlessChrome {
  #process; #profile; #ended; #socket; #page; #onEvent; #answersMs;
  #fault = null;
  #lastId = 0;
  #waiting = new Map();                // by the id of the command: how to end the wait for its answer

  // onEvent gets the events of the page: {method, params}.
  static async start({ onEvent = () => {}, program = PROGRAM, startsMs = STARTS_MS, answersMs = ANSWERS_MS } = {}) {
    if (!program) throw new ChromeIsGone('Google Chrome is not installed');
    const chrome = new HeadlessChrome(onEvent, answersMs);
    try {
      chrome.#run(program);
      await chrome.#connect(startsMs);
      await chrome.#openPage();
      return chrome;
    } catch (error) {
      await chrome.stop();
      throw error;
    }
  }

  constructor(onEvent, answersMs) {
    this.#onEvent = onEvent;
    this.#answersMs = answersMs;
  }

  // The answer: {result} or {error}, as Chrome gives it.
  send(method, params = {}) {
    if (this.#fault) return Promise.reject(this.#fault);
    return new Promise((resolve, reject) => {
      const id = ++this.#lastId;
      const timer = setTimeout(() => this.#giveUp(`Chrome did not answer ${method} within ${this.#answersMs / 1000} s`), this.#answersMs);
      this.#waiting.set(id, { resolve, reject, timer });
      this.#socket.send(JSON.stringify({ id, method, params, sessionId: this.#page }));
    });
  }

  async stop() {
    this.#giveUp('Chrome was stopped');
    this.#socket?.close();
    this.#process.kill();
    await atMost(ENDS_MS, this.#ended);
    this.#process.kill('SIGKILL');     // does nothing to one that has ended
    await this.#ended;
    try { rmSync(this.#profile, { recursive: true, force: true, maxRetries: 10, retryDelay: 100 }); } catch {}
  }

  #run(program) {
    this.#profile = mkdtempSync(join(tmpdir(), 'headless-chrome-'));
    this.#process = spawn(program, ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${this.#profile}`,
      '--no-first-run', '--window-size=1280,800', 'about:blank'], { stdio: 'ignore' });
    this.#ended = new Promise((done) => {
      this.#process.once('exit', done);
      this.#process.once('error', done);
    }).then(() => this.#giveUp('Chrome ended'));
  }

  async #connect(startsMs) {
    const late = Date.now() + startsMs;
    let address;
    while (!(address = this.#address()) && !this.#fault && Date.now() < late) await sleep(100);
    if (address) await atMost(late - Date.now(), this.#open(address));
    if (this.#socket?.readyState !== WebSocket.OPEN) this.#giveUp(`Chrome did not start within ${startsMs / 1000} s`);
    if (this.#fault) throw this.#fault;
  }

  // Ends when the connection is there, or when it will never be.
  #open(address) {
    this.#socket = new WebSocket(address);
    this.#socket.onmessage = ({ data }) => this.#hear(JSON.parse(data));
    return new Promise((done) => {
      this.#socket.onopen = done;
      this.#socket.onclose = this.#socket.onerror = () => { this.#giveUp('Chrome closed the connection'); done(); };
    });
  }

  // Chrome writes down where it listens; undefined until then.
  #address() {
    try {
      const [port, path] = readFileSync(join(this.#profile, 'DevToolsActivePort'), 'utf8').split('\n');
      return port && path ? `ws://127.0.0.1:${port}${path}` : undefined;
    } catch { return undefined; }
  }

  async #openPage() {
    const { result: { targetId } } = await this.send('Target.createTarget', { url: 'about:blank' });
    this.#page = (await this.send('Target.attachToTarget', { targetId, flatten: true })).result.sessionId;
    await this.send('Runtime.enable');
    await this.send('Page.enable');
  }

  #hear(message) {
    if (!message.id) return this.#onEvent(message);
    const wait = this.#waiting.get(message.id);
    this.#waiting.delete(message.id);
    clearTimeout(wait?.timer);
    wait?.resolve(message);
  }

  // The first reason is the one that counts.
  #giveUp(reason) {
    this.#fault ??= new ChromeIsGone(reason);
    for (const { reject, timer } of this.#waiting.values()) {
      clearTimeout(timer);
      reject(this.#fault);
    }
    this.#waiting.clear();
  }
}
