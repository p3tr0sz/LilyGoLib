// The part of web_api_test.mjs about a card that is put in, taken out, unmounted or no good; most of it needs the
// simulator, as the mock looks at no slot. The rules themselves have host tests (services/storage/tests/).
const LOOKS_MS = 2500;                              // the watch looks at the slot once a second
const pause = (ms) => new Promise((done) => setTimeout(done, ms));

export async function testSdCard({ base, cookie, call, check, waitFor, isMock }) {
  console.log('sd card in and out');
  await testRemoval({ call, check });
  if (isMock) return;
  const desk = await listen(base, cookie);
  const watch = {
    call, check, desk,
    put: (card) => call('POST', '/api/_dev/sd', card),
    until: (isRight) => waitFor(async () => (await call('GET', '/api/sd')).json, isRight, LOOKS_MS),
  };
  await testUnmountByPerson(watch);
  await testUnmountWhileInUse(watch);
  await testInAndOut(watch);
  await testBadCard(watch);
  await testSlowBusOnly(watch);
  desk.leave();
}

async function listen(base, cookie) {
  const desk = { cards: [] };
  const socket = new WebSocket(`${base.replace(/^http/, 'ws')}/api/events`, { headers: { cookie } });
  socket.onmessage = (message) => {
    const { t, d } = JSON.parse(message.data);
    if (t === 'sd.changed') desk.cards.push(d);
  };
  await new Promise((done) => { socket.onopen = done; socket.onerror = done; });
  desk.leave = () => socket.close();
  desk.toldSince = () => desk.cards.splice(0);
  return desk;
}

async function testRemoval({ call, check }) {
  const out = await call('POST', '/api/_dev/sd', { present: false });
  check('a card that a test takes out is out at once', out.json?.present === false && out.json.mounted === false, out.json);
  const files = await call('GET', '/api/files?path=/sd'), flash = await call('GET', '/api/files?path=/flash');
  check('no card: 503 sd_missing', files.status === 503 && files.json?.error === 'sd_missing', files.json);
  check('flash still works without a card', flash.status === 200, flash.status);
  await call('POST', '/api/_dev/sd', { present: true });
  const back = await call('GET', '/api/sd');
  check('card back', back.json?.mounted === true, back.json);
}

async function testUnmountByPerson({ call, check, desk, until }) {
  const mounted = await until((sd) => sd.mounted);
  check('a mounted card has its kind and space', mounted.card === 'SDHC' && mounted.fs === 'FAT32' && mounted.total > mounted.free && mounted.free > 0, mounted);
  desk.toldSince();
  const answer = await call('POST', '/api/sd/unmount');
  await pause(LOOKS_MS);
  const told = desk.toldSince(), after = await until((sd) => !sd.mounted);
  check('a card that a person unmounted stays in and unmounted, and that is no error',
    answer.status === 200 && after.present && !after.mounted && after.error === null && after.fs === null && after.card === 'unknown' && after.total === 0, after);
  check('...the desktop is told once', told.length === 1 && told[0].present && !told[0].mounted, told);
  const files = await call('GET', '/api/files?path=/sd');
  check('...its files are not there: 503 sd_missing', files.status === 503 && files.json?.error === 'sd_missing', files.json);
  const again = await call('POST', '/api/sd/mount'), twice = await call('POST', '/api/sd/mount');
  check('...until a person mounts it, also twice', again.status === 200 && twice.status === 200 && (await until((sd) => sd.mounted)).mounted, [again.json, twice.json]);
}

async function testUnmountWhileInUse({ call, check, desk, put, until }) {
  await put({ present: true, is_in_use: true, unseen: true });
  desk.toldSince();
  const refused = await call('POST', '/api/sd/unmount');
  check('a card that another task uses is not unmounted: 503 busy', refused.status === 503 && refused.json?.error === 'busy', refused.json);
  check('...and the person reads that it is busy', /card is busy/i.test(refused.json?.message), refused.json);
  await pause(LOOKS_MS);
  const after = (await call('GET', '/api/sd')).json;
  check('...it stays mounted, and the desktop is told nothing else', after.mounted && desk.toldSince().every((sd) => sd.mounted), after);
  await put({ present: true, unseen: true });
  const free = await call('POST', '/api/sd/unmount');
  check('...and once it is free it is', free.status === 200 && !(await call('GET', '/api/sd')).json.mounted, free.json);
  await call('POST', '/api/sd/mount');
  check('...and mounted again', (await until((sd) => sd.mounted)).mounted);
}

async function testInAndOut({ call, check, desk, put, until }) {
  await call('POST', '/api/sd/unmount');
  desk.toldSince();
  await put({ present: false, unseen: true });
  const gone = await until((sd) => !sd.present);
  await pause(LOOKS_MS);
  let told = desk.toldSince();
  check('a card that is taken out is gone', !gone.present && !gone.mounted && gone.card === null, gone);
  check('...the desktop is told once, also when it was just asking', told.length === 1 && !told[0].present, told);
  const mount = await call('POST', '/api/sd/mount');
  check('...and cannot be mounted: 503 sd_missing', mount.status === 503 && mount.json?.error === 'sd_missing', mount.json);
  desk.toldSince();
  await put({ present: true, unseen: true });
  const back = await until((sd) => sd.mounted);
  told = desk.toldSince();
  check('a card that is put in is mounted, though the last one was unmounted', back.mounted, back);
  check('...the desktop is told once, also when it was asking all the time', told.length === 1 && told[0].mounted, told);
  await put({ present: false, unseen: true });
  const seen = [];
  const pulled = await until((sd) => { seen.push(sd); return !sd.mounted; });
  check('a mounted card that is taken out is not mounted any more', !pulled.present && !pulled.mounted && pulled.total === 0, pulled);
  check('...and has its size for as long as it counts as mounted', seen.every((sd) => !sd.mounted || sd.total > 0), seen);
}

async function testBadCard({ call, check, desk, put, until }) {
  desk.toldSince();
  await put({ present: true, works_up_to_hz: 0, unseen: true });
  const bad = await until((sd) => sd.error);
  check('a card that does not mount is in, and says mount_failed', bad.present && !bad.mounted && bad.error === 'mount_failed' && bad.card === 'unknown', bad);
  const told = desk.toldSince();
  check('...the desktop is told that, and not before that it is in', told.at(-1)?.error === 'mount_failed' && told.every((sd) => sd.error || !sd.present), told);
  const mount = await call('POST', '/api/sd/mount');
  check('...a person who mounts it gets 503', mount.status === 503 && mount.json?.error === 'sd_missing', mount.json);
  await call('POST', '/api/sd/unmount');
  await pause(LOOKS_MS);
  const after = await until((sd) => sd.error);
  check('...and it stays failed after an unmount', after.error === 'mount_failed', after);
  await put({ present: false });
  const gone = await until((sd) => !sd.present);
  check('...until it is taken out', gone.error === null, gone);
}

async function testSlowBusOnly({ check, put, until }) {
  const slow = await put({ present: true, works_up_to_hz: 1000000, try_ms: 50 });
  check('a card that only works at the slowest speed is mounted', slow.json?.mounted === true && slow.json.error === null, slow.json);
  await put({ present: true });
  check('...and a good one after it', (await until((sd) => sd.mounted)).mounted);
  const bad = await put({ present: true, works_up_to_hz: 0 });
  check('a bad one in place of a mounted one is not taken for that', bad.json?.mounted === false && bad.json.error === 'mount_failed', bad.json);
  await put({ present: true });
  check('...and a good one after it, too', (await until((sd) => sd.mounted)).mounted);
}
