// The web API of one watch, for scripts that go on while the watch is busy or has no network (soak_test.mjs).
import { patiently, realClock } from './patient_request.mjs';

const ASK_EVERY_MS = 3000;
const ONE_ANSWER_MS = 8000;
const FIRST_ANSWER_MS = 30 * 1000;          // a wrong address never answers
const AWAY_MS = 10 * 60 * 1000;             // a watch that has answered comes back
const TELL_AFTER_MS = 30 * 1000;            // shorter waits are normal once it has answered

const minutesOrSeconds = (ms) => (ms < 60000 ? `${ms / 1000} s` : `${ms / 60000} min`);

export class WatchClient {
  #base; #say; #fetch; #clock;
  #cookie = '';
  #answered = false;

  constructor(base, { say = console.log, fetch = globalThis.fetch, clock = realClock } = {}) {
    this.#base = base.replace(/\/$/, '');
    this.#say = say;
    this.#fetch = fetch;
    this.#clock = clock;
  }

  // The JSON of the answer. An error has the `status` of the answer, or none when there was no whole answer.
  async get(path) { return (await this.#ask('GET', path)).json; }

  // Sent again when no answer came, so only for requests that may arrive twice.
  async post(path, body) { return (await this.#ask('POST', path, body)).json; }

  async pair(pin) {
    const { headers } = await this.#ask('POST', '/api/auth/pair', { pin });
    this.#cookie = headers.get('set-cookie').split(';')[0];
  }

  async #ask(method, path, body) {
    let told = false;
    const limitMs = () => (this.#answered ? AWAY_MS : FIRST_ANSWER_MS);
    const onWait = (error, waited) => {
      if (told || (this.#answered && waited < TELL_AFTER_MS)) return;
      told = true;
      this.#say(`waiting up to ${minutesOrSeconds(limitMs())}: ${error.message}`);
    };
    return patiently(() => this.#askOnce(method, path, body), { everyMs: ASK_EVERY_MS, limitMs, onWait, clock: this.#clock });
  }

  async #askOnce(method, path, body) {
    const response = await this.#fetch(this.#base + path, {
      method, signal: AbortSignal.timeout(ONE_ANSWER_MS), body: body && JSON.stringify(body),
      headers: { cookie: this.#cookie, 'content-type': 'application/json' },
    }).catch((error) => { throw new Error(`no answer from ${this.#base} (${error.cause?.code ?? error.message})`); });
    this.#answered = true;
    const json = await response.json().catch(() => undefined);
    if (!response.ok) {
      const { status } = response;
      throw Object.assign(new Error(`${method} ${path}: ${status} ${json?.message ?? ''}`.trimEnd()), { status });
    }
    if (json === undefined) throw new Error(`the answer to ${method} ${path} was cut off`);
    return { json, headers: response.headers };
  }
}
