// The part of web_api_test.mjs about the microphone, the speaker and the LoRa radio of the simulator: one owner at a
// time, an app or the web desktop. Recorder, Walkie Talkie, Player and LoRaWAN are not in the simulator, so its sample
// app takes their place and holds what they declare (POST /api/_dev/sample {"action":"open_as_recorder"}).
import { closeMessage, DEFAULT_RAM } from './web_api_test_memory.mjs';

const WAV_HEADER = 44, BYTES_PER_MS = 32;       // 16 kHz, 16 bit, mono
const pause = (ms) => new Promise((done) => setTimeout(done, ms));

export async function testParts({ call, check, waitFor, closeApp, download, folder }) {
  console.log('one owner of the microphone, the speaker and the LoRa radio');
  const state = async () => (await call('GET', '/api/_dev/resources')).json;
  const recorder = async () => (await call('GET', '/api/recorder')).json;
  const watch = {
    call, check, until: waitFor, state, recorder, download, closeApp,
    openAs: async (what) => { await call('POST', '/api/_dev/sample', { action: `open_as_${what}` }); return state(); },
    closeSample: async () => { await call('POST', '/api/_dev/sample', { action: 'close' }); return waitFor(state, (s) => s?.held?.length === 0); },
    launch: async (name) => (await call('POST', '/api/_dev/launch', { name })).json,
    lines: async () => ((await call('GET', '/api/logs')).json?.lines ?? []).map((line) => line.text),
    tune: `${folder}/tune.wav`, take: `${folder}/take.wav`,
  };
  watch.record = (path = watch.take, more = {}) => call('POST', '/api/recorder/start', { path, ...more });
  watch.delay = (delays) => call('POST', '/api/_dev/parts', delays);
  watch.radio = async () => (await call('GET', '/api/_dev/parts')).json?.lora;
  watch.pretend = (name) => call('POST', '/api/_dev/app', { name });
  watch.exists = async (path) => (await call('GET', `/api/files/content?path=${encodeURIComponent(path)}`)).status === 200;
  watch.lastRefusal = async (app) => (await watch.lines()).findLast((line) => line.startsWith(`refused '${app}'`));
  watch.isIdle = () => waitFor(recorder, (r) => r?.state === 'idle');

  await makeTune(watch);
  await testAppKeepsTheDesktopOut(watch);
  await testRecordingEndsForRecorder(watch);
  await testRecordingGoesOnForMic(watch);
  await testRecordingEndsByItself(watch);
  await testRecordingEndsForPlayers(watch);
  await testAppOpensBeforeTheFirstSound(watch, folder);
  await testAppOpensBeforeTheWorker(watch, folder);
  await testMusicStopsForPlayer(watch);
  await testMusicThatDoesNotStop(watch);
  await testLoraIsHandedOver(watch);
  await testWaitingPacketsAreDropped(watch);
  await testLoraRestsForWalkie(watch);
  await testAppWithoutMemory(watch);
  await testRefusedPart(watch);
  await testStartAndOpenAtOnce(watch);
  await call('DELETE', `/api/files?path=${encodeURIComponent(folder)}&recursive=1`);
}

const isFree = (s, ...parts) => parts.every((part) => s?.holders?.[part] === 0);
const areSoundsFree = (s) => isFree(s, 'Microphone', 'Speaker');
const isOpenWith = (s, ...parts) => s?.held?.join() === parts.join() && parts.every((part) => s.holders?.[part] === 1);
const isRefusedFor = (r, app) => r.status === 503 && r.json?.error === 'busy' && r.json.app === app &&
  r.json.message === `Close ${app} on the watch to use it here`;

// A recording of two seconds, to be played later.
async function makeTune({ call, check, record, state, until, tune }) {
  const start = await record(tune);
  const during = await state();
  await pause(2000);
  const stop = await call('POST', '/api/recorder/stop', {});
  const after = await until(state, areSoundsFree);
  check('the desktop holds the microphone while it records, and no longer',
    start.status === 200 && during.holders?.Microphone === 1 && stop.status === 200 && areSoundsFree(after), { start: start.json, during, stop: stop.json, after });
}

async function testAppKeepsTheDesktopOut(watch) {
  const { call, check, launch, openAs, closeSample, closeApp, record, state, tune } = watch;
  const play = () => call('POST', '/api/audio/play', { path: tune });

  let open = await launch('Music Eyes');
  let refused = await record();
  check('Music Eyes holds the microphone: the desktop does not record',
    isOpenWith(open, 'Microphone') && isRefusedFor(refused, 'Music Eyes'), { open, refused: refused.json });
  check('...and the microphone is free after it closed', areSoundsFree(await closeApp()), await state());

  open = await launch('LoRa Hub');
  const lora = [await call('GET', '/api/lora/config'), await call('PATCH', '/api/lora/config', { sf: 9 }), await call('POST', '/api/lora/send', { text: 'x' })];
  check('LoRa Hub holds the LoRa radio: the desktop neither reads its settings nor changes them nor sends',
    isOpenWith(open, 'LoRa radio') && lora.every((r) => isRefusedFor(r, 'LoRa Hub')), { open, lora: lora.map((r) => r.json) });
  check('...and the radio is free after it closed', isFree(await closeApp(), 'LoRa radio'), await state());

  open = await openAs('player');
  refused = await play();
  check('Player holds the speaker: the desktop does not play', isOpenWith(open, 'Speaker') && isRefusedFor(refused, 'Sample'),
    { open, refused: refused.json });
  await closeSample();

  open = await openAs('recorder');
  refused = [await record(), await play()];
  check('Recorder holds both: the desktop does neither',
    isOpenWith(open, 'Microphone', 'Speaker') && refused.every((r) => isRefusedFor(r, 'Sample')), { open, refused: refused.map((r) => r.json) });
  check('...and both are free after it closed', areSoundsFree(await closeSample()), await state());
}

// The recording as it is on the card: is it a whole WAV of at least so many milliseconds?
async function isSaved({ download, recorder }, path, atLeastMs) {
  const wav = await download(path);
  const { path: last, elapsed_ms: elapsed } = await recorder();
  const bytes = wav.length - WAV_HEADER;
  return wav.toString('ascii', 0, 4) === 'RIFF' && wav.readUInt32LE(40) === bytes && last === path &&
    Math.abs(bytes / BYTES_PER_MS - elapsed) <= 1 && elapsed >= atLeastMs;
}

async function testRecordingEndsForRecorder(watch) {
  const { check, record, openAs, closeSample, isIdle, lines, state, take } = watch;
  await record();
  await pause(1000);
  const open = await openAs('recorder');
  const ended = await isIdle();
  check('Recorder opens while the desktop records: it gets the microphone and the speaker',
    isOpenWith(open, 'Microphone', 'Speaker'), open);
  check('...and the recording is saved up to there', ended?.state === 'idle' && await isSaved(watch, take, 700), ended);
  const handedOver = (await lines()).findLast((line) => line.includes('the microphone is free after')) ?? '';
  const ms = Number(handedOver.match(/after ([\d.]+) ms/)?.[1] ?? NaN);
  check(`...the app waited ${ms} ms for the microphone`, ms < 500, handedOver);
  await closeSample();
  const again = await record();
  check('...and the desktop records again after it closed', again.status === 200 && (await state()).holders?.Microphone === 1, again.json);
  await watch.call('POST', '/api/recorder/stop', {});
}

// Decided by the user: these apps only show what they hear, so a recording is worth more.
async function testRecordingGoesOnForMic(watch) {
  const { call, check, record, recorder, launch, openAs, closeSample, lastRefusal, take } = watch;
  for (const app of ['Mic', 'Music Eyes']) {
    await record();
    await pause(700);
    const refused = await launch(app);
    const said = await lastRefusal(app);
    check(`${app} does not open while the desktop records, and says why`, refused?.app === '' && refused.message_open === true &&
      refused.holders?.Microphone === 1 && said === `refused '${app}': Microphone is in use by the web desktop.`, { refused, said });
    await closeMessage(watch);
    await pause(700);
    const during = await recorder();
    const stop = await call('POST', '/api/recorder/stop', {});
    check('...the recording goes on and is complete', during?.state === 'recording' && stop.status === 200 &&
      stop.json.duration_ms >= 1300 && await isSaved(watch, take, 1300), { during, stop: stop.json });
  }
  const open = await openAs('mic');
  check('...and Mic opens once the recording has ended', isOpenWith(open, 'Microphone'), open);
  await closeSample();
}

// `max_s` has passed: the microphone is off and free, not only the recorder at rest.
async function testRecordingEndsByItself(watch) {
  const { check, record, openAs, closeSample, isIdle, state, until, take } = watch;
  await record(take, { max_s: 1 });
  const ended = await isIdle();
  const after = await until(state, areSoundsFree, 1500);
  check('a recording ends by itself after max_s, is saved and leaves the microphone', ended?.state === 'idle' && ended.elapsed_ms === 1000 &&
    await isSaved(watch, take, 1000) && areSoundsFree(after), { ended, after });
  const open = await openAs('mic');
  check('...and Mic opens then', isOpenWith(open, 'Microphone'), open);
  await closeSample();
}

// These two hold no microphone, but nothing is recorded while they play. The desktop looks once a second.
async function testRecordingEndsForPlayers(watch) {
  const { check, record, pretend, isIdle, state, until, take } = watch;
  for (const app of ['Player', 'Net Radio']) {
    await record();
    await pause(600);
    await pretend(app);
    const ended = await isIdle();
    const after = await until(state, areSoundsFree, 1500);
    check(`${app} opens while the desktop records: the recording ends and is saved`,
      ended?.state === 'idle' && areSoundsFree(after) && await isSaved(watch, take, 400), { ended, after });
    await pretend('');
    await watch.call('POST', '/api/recorder/stop', {});
  }
}

// The start of a recording makes the folder and the file first, 600 ms each on this slow card. Only then does it read.
async function testAppOpensBeforeTheFirstSound(watch, folder) {
  const { check, record, recorder, openAs, closeSample, delay, download, exists, lines, state, take } = watch;
  const before = { take: await download(take), last: (await recorder()).path };
  const handovers = async () => (await lines()).filter((line) => line.includes('recording ended, the microphone')).map((line) => Number(line.match(/is free after ([\d.]+) ms/)?.[1] ?? NaN));
  for (const [step, wait, path] of [['folder', 300, `${folder}/never.wav`], ['file', 900, `${folder}/never.wav`], ['file', 900, take]]) {
    const what = `Recorder opens while a recording still makes its ${step}${path === take ? ', over an older one' : ''}`;
    const countBefore = (await handovers()).length;
    await delay({ card_ms: 600 });
    const [start, open] = await Promise.all([record(path), pause(wait).then(() => openAs('recorder'))]);
    await delay({ card_ms: 0 });
    check(`${what}: the desktop is told so`, isOpenWith(open, 'Microphone', 'Speaker') && isRefusedFor(start, 'Sample'), { start: start.json, open });
    const waited = (await handovers()).slice(countBefore);
    check('...the app does not wait for the card', waited.length === 1 && waited[0] < 100, waited);
    const now = await recorder();
    const left = { new: await exists(`${folder}/never.wav`), unfinished: await exists(`${path}.tmp`) };
    check('...no file is left, the older one is as it was', !left.new && !left.unfinished && before.take.equals(await download(take)) &&
      now.state === 'idle' && now.path === before.last, { left, now });
    await closeSample();
  }
  await delay({ card_ms: 600 });
  const [start] = await Promise.all([record(), pause(300).then(() => openAs('recorder')).then(closeSample)]);
  await delay({ card_ms: 0 });
  check('...and the desktop is told to try again when the app is closed by then', start.status === 503 && start.json?.error === 'busy' &&
    start.json.app === undefined && areSoundsFree(await state()), start.json);
}

// Two scans keep both worker tasks busy, so the recording waits for one with its file already made.
async function testAppOpensBeforeTheWorker(watch, folder) {
  const { call, check, record, openAs, closeSample, exists, until, state } = watch;
  const path = `${folder}/late.wav`;
  await call('POST', '/api/wifi/scan', {});
  await call('POST', '/api/ble/scan', { seconds: 3 });
  const start = await record(path);
  const { workers } = (await call('GET', '/api/monitor')).json;
  const open = await openAs('recorder');
  await closeSample();
  const ended = await until(watch.recorder, (r) => r?.state === 'idle', 10000);
  check('Recorder opens while the recording still waits for a worker: it gets the microphone, and no file is left', workers.waiting === 1 &&
    start.status === 200 && isOpenWith(open, 'Microphone', 'Speaker') && ended?.state === 'idle' && !(await exists(path)) && !(await exists(`${path}.tmp`)),
    { workers, start: start.json, open, ended });
  const again = await record(path);
  await pause(300);
  const stop = await call('POST', '/api/recorder/stop', {});
  check('...and the desktop records again', again.status === 200 && stop.status === 200 && await exists(path) && areSoundsFree(await until(state, areSoundsFree)), { again: again.json, stop: stop.json });
}

async function testMusicStopsForPlayer(watch) {
  const { call, check, openAs, closeSample, state, until, tune } = watch;
  const audio = async () => (await call('GET', '/api/audio')).json;
  const play = () => call('POST', '/api/audio/play', { path: tune });
  await play();
  const playing = await state();
  const open = await openAs('player');
  const now = await audio();
  check('Player opens while the desktop plays: the music has stopped and the app has the speaker',
    playing.holders?.Speaker === 1 && isOpenWith(open, 'Speaker') && now.playing === false, { playing, open, now });
  await closeSample();
  const again = await play();
  check('...and the desktop plays again after it closed', again.status === 200 && (await audio()).playing === true, again.json);
  const ended = await until(state, areSoundsFree, 6000);
  check('the speaker is free again when the music has ended by itself', areSoundsFree(ended) && (await audio()).playing === false, ended);
  await play();
  await call('POST', '/api/audio/stop', {});
  check('...and when the desktop stops it', areSoundsFree(await state()), await state());
}

// The player takes longer than the app can wait: two owners at once would be worse than no app.
async function testMusicThatDoesNotStop(watch) {
  const { call, check, delay, openAs, closeSample, lastRefusal, state, until, tune } = watch;
  const playing = async () => (await call('GET', '/api/audio')).json?.playing;
  await call('POST', '/api/audio/play', { path: tune });
  await delay({ player_stop_ms: 2500 });
  const refused = await openAs('player');
  await delay({ player_stop_ms: 0 });
  const said = await lastRefusal('Sample');
  check('music that does not stop in time: Player does not open, and says why', refused?.held?.length === 0 && refused.holders?.Speaker === 1 &&
    refused.message_open === true && await playing() === true && said === "refused 'Sample': Speaker is in use by the web desktop.", { refused, said });
  const after = await until(state, areSoundsFree, 5000);
  check('...the speaker is free once it has stopped', areSoundsFree(after) && await playing() === false, after);
  await closeMessage(watch);
  const open = await openAs('player');
  check('...and Player opens then', isOpenWith(open, 'Speaker'), open);
  await closeSample();
}

async function testLoraIsHandedOver(watch) {
  const { call, check, launch, closeApp, lines, radio, state } = watch;
  const releases = async () => (await lines()).filter((line) => line === '[web] LoRa released').length;
  const receives = async () => (await call('POST', '/api/_dev/lora', { text: 'anybody there?' })).json?.received;
  const listen = (on) => call('PATCH', '/api/lora/config', { listen: on });
  await listen(true);
  const before = await releases();
  const desktop = { state: await state(), receives: await receives(), radio: await radio() };
  const open = await launch('LoRa Hub');
  const left = await radio();
  const atOnce = await releases();
  check('LoRa Hub opens while the desktop listens: the desktop has left the radio by then',
    desktop.state.holders?.['LoRa radio'] === 1 && desktop.receives === true && isOpenWith(open, 'LoRa radio') &&
    atOnce === before + 1 && await receives() === false, { desktop, open, before, atOnce });
  check('...in standby: the radio itself receives nothing any more', desktop.radio?.receiving === true && left?.receiving === false, { desktop: desktop.radio, left });
  await pause(2500);                            // the desktop looks at its tools once a second
  check('...and does not touch it again while the app is open', await releases() === atOnce && isOpenWith(await state(), 'LoRa radio'));
  await closeApp();
  const again = await listen(true);
  check('...and listens again after it closed', again.status === 200 && await receives() === true, again.json);
  await listen(false);
}

// Packets that wait while one is on air belong to the desktop's turn, not to the one after the app.
async function testWaitingPacketsAreDropped(watch) {
  const { call, check, delay, launch, closeApp, radio } = watch;
  const before = (await radio()).sent;
  await delay({ lora_send_ms: 3000 });
  for (let i = 0; i < 4; i++) await call('POST', '/api/lora/send', { text: `waiting ${i}` });
  const onAir = await watch.until(radio, (r) => r?.sent === before + 1);
  const open = await launch('LoRa Hub');
  await delay({ lora_send_ms: 100 });
  await closeApp();
  const again = await call('PATCH', '/api/lora/config', { listen: true });
  await pause(800);
  const after = await radio();
  check('packets that still waited when LoRa Hub opened are not sent after it closed', onAir?.sent === before + 1 &&
    isOpenWith(open, 'LoRa radio') && again.status === 200 && after.sent === before + 1, { before, onAir, open, after });
  await call('PATCH', '/api/lora/config', { listen: false });
}

// Walkie Talkie talks over ESP-NOW and does not hold the LoRa radio, but the desktop's rests meanwhile.
async function testLoraRestsForWalkie(watch) {
  const { call, check, pretend, radio, state, until } = watch;
  const listen = (on) => call('PATCH', '/api/lora/config', { listen: on });
  await listen(true);
  const before = { radio: await radio(), state: await state() };
  await pretend('Walkie Talkie');
  const after = await until(state, (s) => isFree(s, 'LoRa radio'));
  const resting = await radio();
  check('Walkie Talkie opens while the desktop listens: the desktop leaves the LoRa radio', before.radio?.receiving === true &&
    before.state.holders?.['LoRa radio'] === 1 && isFree(after, 'LoRa radio') && resting?.receiving === false, { before, after, resting });
  await pretend('');
  const again = await listen(true);
  check('...and listens again after it closed', again.status === 200 && (await radio())?.receiving === true, again.json);
  await listen(false);
}

async function testAppWithoutMemory(watch) {
  const { call, check, record, openAs, isIdle, lastRefusal, state, take } = watch;
  await record();
  await pause(700);
  await call('POST', '/api/_dev/memory', { free: 5 * 1024, largest: 4 * 1024 });
  const refused = await openAs('recorder');
  await call('POST', '/api/_dev/memory', DEFAULT_RAM);
  await closeMessage(watch);
  await isIdle();
  const said = await lastRefusal('Sample');
  check('an app that is refused for memory gives the parts back',
    refused?.held?.length === 0 && areSoundsFree(refused) && said?.includes('Not enough memory'), { refused, said });
  check('...the recording it ended is saved', await isSaved(watch, take, 400), await watch.recorder());
  const again = await record();
  check('...and the desktop has the microphone again', again.status === 200, again.json);
  await call('POST', '/api/recorder/stop', {});
}

async function testRefusedPart(watch) {
  const { call, check, record, recorder, openAs, state } = watch;
  await call('POST', '/api/_dev/refuse', { resource: 'Speaker' });
  const refused = await openAs('recorder');
  await closeMessage(watch);
  check('Recorder without its second part gives the first one back', refused?.held?.length === 0 && areSoundsFree(refused), refused);
  await call('POST', '/api/_dev/refuse', { resource: 'Microphone' });
  const answer = await record();
  check('a refused microphone: the desktop is told why and records nothing',
    answer.status === 503 && answer.json?.message === 'Microphone refused (simulator test).' && (await recorder()).state === 'idle' &&
    areSoundsFree(await state()), answer.json);
}

// Whoever is first, the app ends up with the parts and the recorder at rest.
async function testStartAndOpenAtOnce(watch) {
  const { check, record, openAs, closeSample, isIdle, state } = watch;
  let rounds = 0;
  for (; rounds < 5; rounds++) {
    const [, start] = await Promise.all([openAs('recorder'), pause(rounds * 5).then(() => record())]);
    const open = await state();
    const isRight = isOpenWith(open, 'Microphone', 'Speaker') && [200, 503].includes(start.status) && (await isIdle())?.state === 'idle';
    if (!isRight || !areSoundsFree(await closeSample())) break;
  }
  check('an app opened in the moment a recording starts has the microphone, 5 times', rounds === 5, { rounds, state: await state() });
}
