// The part of web_ui_test.mjs about an app on the watch that pauses the web desktop or Wi-Fi: the desktop says so at once
// and comes back by itself soon after the app has closed.
const pause = (ms) => new Promise((done) => setTimeout(done, ms));
const BANNER = 'document.querySelector(".banner")?.textContent ?? ""';
// Its longest wait between two tries, and one try, both 2 s; and a moment for the page to draw.
const BACK_MS = 2000 + 2000 + 500;

export async function testPauses({ js, go, call, check, waitFor }) {
  console.log('an app on the watch pauses the desktop');
  const watch = { js, go, call, check, waitFor };
  await testDesktopPause(watch);
  await testUnexpectedDrop(watch);
  if ((await call('GET', '/api/_dev/resources')).ok) await testBluetoothApp(watch);      // the mock has no watch apps
}

const openQuietApp = (call, services, open_ms) => call('POST', '/api/_dev/pauses', { services, open_ms });
const isConnected = 'document.querySelector(".link-dot.on") && !document.querySelector(".banner")';

async function openDesktop({ go, waitFor }) {
  await go('');
  return waitFor(isConnected);
}

// The tray has a note with this title and text.
const hasNote = ({ js }, title, text) => js(`document.querySelector('.tray-btn').click();
  const ok = [...document.querySelectorAll('.tray-panel .note')].some((n) =>
    n.querySelector('b')?.textContent === ${JSON.stringify(title)} && n.textContent.includes(${JSON.stringify(text)}));
  if (document.querySelector('.tray-panel')) document.querySelector('.tray-btn').click();
  return ok;`);

async function testDesktopPause(watch) {
  const { js, call, check, waitFor } = watch;
  const OPEN_MS = 7000;             // long enough for more tries than the waits of an ordinary drop would allow
  await openDesktop(watch);
  const start = Date.now();
  await openQuietApp(call, ['web_desktop'], OPEN_MS);
  const isTold = await waitFor(`/The desktop is paused while Sample is open on the watch/.test(${BANNER})`, 2500);
  const told = Date.now() - start;
  check('the banner says at once that the desktop is paused, and for which app', isTold && told < 2500, { told, banner: await js(`return ${BANNER};`) });
  check('...so does the tray', await hasNote(watch, 'Desktop paused', 'Sample on the watch has taken the desktop off the network.'));
  await pause(OPEN_MS / 2);
  check('...and the banner stays while the page tries again', /The desktop is paused/.test(await js(`return ${BANNER};`)), await js(`return ${BANNER};`));
  const isBack = await waitFor(isConnected, OPEN_MS + BACK_MS);
  const took = Date.now() - start - OPEN_MS;
  check('...the desktop is back by itself soon after the app has closed', isBack && took < BACK_MS, { took });
}

// The reason of the last pause is not kept.
async function testUnexpectedDrop(watch) {
  const { js, call, check, waitFor } = watch;
  if (!(await call('POST', '/api/_dev/network', { down_ms: 6000 })).ok) return;          // simulator only
  await waitFor(`${BANNER} !== ""`, 1500);
  check('a drop without a reason gets no banner at first', await js(`return ${BANNER};`) === '', await js(`return ${BANNER};`));
  const isTold = await waitFor(`/^Reconnecting to the watch/.test(${BANNER})`, 4000);
  check('...and after 3 s one without an app', isTold, await js(`return ${BANNER};`));
  check('...which goes when the watch answers again', await waitFor(isConnected, 15000));
}

async function testBluetoothApp(watch) {
  const { js, call, check, waitFor } = watch;
  await openDesktop(watch);
  await js('window.wentAway = 0; new MutationObserver(() => { if (/Wi-Fi is paused while BLE Scanner/.test(document.querySelector(".banner")?.textContent)) window.wentAway++; }).observe(document.body, { childList: true, subtree: true });');
  await call('POST', '/api/_dev/launch', { name: 'BLE Scanner' });
  check('a Bluetooth app on the watch: the banner says Wi-Fi is paused, and for which app', await waitFor('window.wentAway > 0'));
  check('...so does the tray, with the reason', await hasNote(watch, 'Wi-Fi paused', 'BLE Scanner on the watch needs Bluetooth'));
  // The simulator keeps its link for the tests, like a watch that could not pause after it had said so.
  check('...a page that was told but not cut off is back within seconds', await waitFor(isConnected, BACK_MS));
  for (let i = 0; i < 3; i++) {          // back on the watch, once its open slide is over
    await pause(400);
    await call('POST', '/api/input', { type: 'swipe', x: 40, y: 220, x2: 470, y2: 220 });
    if ((await (await call('GET', '/api/_dev/resources')).json())?.app === '') break;
  }
}
