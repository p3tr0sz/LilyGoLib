// The part of web_api_test.mjs about services that pause while an app is open, and come back when it closes
// (simulator only).
const RETRY_MS = 5000;

export async function testPauses({ call, check, waitFor, closeApp }) {
  console.log('services that pause for an app');
  const state = async () => (await call('GET', '/api/_dev/resources')).json;
  const watch = {
    call, check, waitFor, closeApp, state,
    launch: async (name) => (await call('POST', '/api/_dev/launch', { name })).json,
    refuse: (resource) => call('POST', '/api/_dev/refuse', { resource }),
    count: async (text) => ((await call('GET', '/api/logs')).json?.lines ?? []).filter((line) => line.text === text).length,
  };
  await testWifiThatDoesNotComeBack(watch);
  await testNewWantBeforeTheRetry(watch);
  await testLinkThatDoesNotComeBack(watch);
}

const STAYED_OFF = 'Wi-Fi stayed off after Bluetooth: Wi-Fi radio refused (simulator test).';

async function testWifiThatDoesNotComeBack({ check, waitFor, closeApp, state, launch, refuse, count }) {
  const failures = await count(STAYED_OFF), returns = await count('Wi-Fi is back.');
  await launch('BLE Scanner');
  await refuse('Wi-Fi radio');
  const closed = await closeApp(), start = Date.now();
  check('Wi-Fi does not start after an app: it stays wanted, and nothing else is held',
    closed.gates['Wi-Fi'].running === false && closed.gates['Wi-Fi'].wanted === 2 && closed.gates['Wi-Fi'].hushes === 0, closed.gates);
  const back = await waitFor(state, (s) => s?.gates['Wi-Fi'].running, 2 * RETRY_MS);
  const took = Date.now() - start;
  check('...it is started again after 5 s', back.gates['Wi-Fi'].running && took > RETRY_MS / 2, { took });
  check('...the log says so once each way', await count(STAYED_OFF) === failures + 1 && await count('Wi-Fi is back.') === returns + 1);
}

async function testNewWantBeforeTheRetry({ call, check, state, launch, refuse, closeApp }) {
  await launch('BLE Scanner');
  await call('POST', '/api/_dev/wifi-switch', { on: false });
  await refuse('Wi-Fi radio');
  await closeApp();
  const { json } = await call('POST', '/api/_dev/wifi-switch', { on: true });
  check('a new want does not wait for the 5 s', json.gates['Wi-Fi'].running && json.gates['Wi-Fi'].wanted === 2, json.gates);
  check('...and nothing is paused at the end', (await state()).gates['Wi-Fi'].hushes === 0);
}

// The web desktop's server did not start: Wi-Fi stays up for everybody else. (The simulator's link stays up during a
// pause for Bluetooth, so the test can look.)
async function testLinkThatDoesNotComeBack({ check, waitFor, closeApp, state, launch, refuse, count }) {
  const STAYED_OFF = "Web desktop link stayed off: The web desktop couldn't get back online.";
  const failures = await count(STAYED_OFF);
  const opened = await launch('BLE Scanner');
  check('the link of the web desktop goes with Wi-Fi',
    opened.gates['Web desktop link'].running === false && opened.gates['Web desktop link'].wanted === 0, opened.gates);
  await refuse('Web desktop link');
  const closed = await closeApp();
  check('a web desktop that does not start leaves Wi-Fi up',
    closed.gates['Wi-Fi'].running && closed.gates['Web desktop link'].running === false, closed.gates);
  const back = await waitFor(state, (s) => s?.gates['Web desktop link'].running, 2 * RETRY_MS);
  check('...and is started again after 5 s, with one line in the log',
    back.gates['Web desktop link'].running && await count(STAYED_OFF) === failures + 1, back.gates);
}
