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
  watch.record = (path = watch.take) => call('POST', '/api/recorder/start', { path });
  watch.isIdle = () => waitFor(recorder, (r) => r?.state === 'idle');

  await makeTune(watch);
  await testAppKeepsTheDesktopOut(watch);
  await testRecordingEndsForRecorder(watch);
  await testRecordingGoesOnForMic(watch);
  await testMusicStopsForPlayer(watch);
  await testLoraIsHandedOver(watch);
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
  const { call, check, record, recorder, launch, openAs, closeSample, lines, state, take } = watch;
  for (const app of ['Mic', 'Music Eyes']) {
    await record();
    await pause(700);
    const refused = await launch(app);
    const said = (await lines()).findLast((line) => line.startsWith(`refused '${app}'`));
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

async function testLoraIsHandedOver(watch) {
  const { call, check, launch, closeApp, lines, state } = watch;
  const releases = async () => (await lines()).filter((line) => line === '[web] LoRa released').length;
  const receives = async () => (await call('POST', '/api/_dev/lora', { text: 'anybody there?' })).json?.received;
  const listen = (on) => call('PATCH', '/api/lora/config', { listen: on });
  await listen(true);
  const before = await releases();
  const desktop = { state: await state(), receives: await receives() };
  const open = await launch('LoRa Hub');
  const atOnce = await releases();
  check('LoRa Hub opens while the desktop listens: the desktop has left the radio by then',
    desktop.state.holders?.['LoRa radio'] === 1 && desktop.receives === true && isOpenWith(open, 'LoRa radio') &&
    atOnce === before + 1 && await receives() === false, { desktop, open, before, atOnce });
  await pause(2500);                            // the desktop looks at its tools once a second
  check('...and does not touch it again while the app is open', await releases() === atOnce && isOpenWith(await state(), 'LoRa radio'));
  await closeApp();
  const again = await listen(true);
  check('...and listens again after it closed', again.status === 200 && await receives() === true, again.json);
  await listen(false);
}

async function testAppWithoutMemory(watch) {
  const { call, check, record, openAs, isIdle, lines, state, take } = watch;
  await record();
  await pause(700);
  await call('POST', '/api/_dev/memory', { free: 5 * 1024, largest: 4 * 1024 });
  const refused = await openAs('recorder');
  await call('POST', '/api/_dev/memory', DEFAULT_RAM);
  await closeMessage(watch);
  await isIdle();
  const said = (await lines()).findLast((line) => line.startsWith("refused 'Sample'"));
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
