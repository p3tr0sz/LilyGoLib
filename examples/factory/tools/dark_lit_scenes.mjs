// For dark_app_test.mjs: what has to be seen lights the display and keeps it lit, and gives it back on every way out.
import { ONLY_BUTTON, SAVED_PERCENT, START_BUTTON, TIMEOUT_S } from './dark_watch.mjs';
import { sleep } from './fresh_watch.mjs';

const WEB_DESKTOP_ROW = [250, 395], WEB_DESKTOP_SWITCH = [420, 112], SET_UP_FROM_PHONE = [250, 357];
const NFC_CONNECT = [250, 267], NFC_CLOSE = [250, 348];

async function whatHasToBeSeen(dark, watch) {
  await dark.open('Stopwatch');
  await dark.tap(...START_BUTTON);
  await dark.expectDark('before a message');
  await dark.notify('Rain soon');
  await dark.expectLitAtOnce('a message');
  dark.check('a message: it is on the screen', (await watch.resources()).message_open
    && !(await dark.isBlack('message')), 'the screen is black, or it is not open');
  await dark.expectStaysLit('until the message is answered');
  await dark.tap(...ONLY_BUTTON);
  await dark.expectDark('after the answer');

  await Promise.all([dark.notify('And hail'), watch.tap(5, 5), dark.settings({ brightness: SAVED_PERCENT })]);
  await dark.expectLit('a message, a touch and the desktop at once');
  if ((await watch.resources()).message_open) await dark.tap(...ONLY_BUTTON);
  await dark.expectStopwatchRuns('a message, a touch and the desktop at once');

  await dark.expectDark('before the power menu');
  await watch.call('POST', '/api/input', { type: 'button', name: 'power_menu' });
  await sleep(300);
  await dark.expectLitAtOnce('the power menu');
  await dark.expectStaysLit('while the power menu is open');
  await dark.backSwipe();
  await dark.expectDark('after the power menu');
  await dark.expectApp('after the power menu', 'Stopwatch');

  await dark.closeFromOutside();
  await dark.expectLit('the app is closed in the dark');
  await dark.expectApp('the app is closed in the dark', '');
  dark.check('the app is closed in the dark: the face is there', !(await dark.isBlack('closed in the dark')), 'black');
  await dark.expectDark('the face after that');
}

async function staysLit(dark, app, leave) {
  await dark.open(app);
  await dark.expectStaysLit(app);
  await leave();
  await sleep(1000);
  await dark.expectApp(`${app} is left`, '');
  await dark.expectDark(`${app} is left`);
  await dark.watch.wake();
}

async function startIsRefused(dark, app) {
  await dark.watch.call('POST', '/api/_dev/memory', { psram: 50_000 });
  await dark.watch.launch(app);
  await sleep(1000);
  await dark.expectApp(`no memory for ${app}`, '');
  await dark.watch.call('POST', '/api/_dev/memory', { psram: 4_000_000 });
  await dark.tap(...ONLY_BUTTON);                      // of the message that says so
  await dark.expectDark(`${app} was refused`);
  await dark.watch.wake();
}

async function appsThatStayLit(dark) {
  for (const app of ['QR Code', 'Music Eyes', 'Display Test']) {
    await staysLit(dark, app, dark.backSwipe);
    await startIsRefused(dark, app);
  }
  await staysLit(dark, 'QR Code', dark.closeFromOutside);   // the other two only end in their own back handler
}

// Back from a page that stays lit, and out of the app from there.
async function pageStaysLit(dark, app, row) {
  await dark.open(app);
  await dark.tap(...row);
  await dark.expectStaysLit(`a page of ${app}`);
  await dark.backSwipe();
  await dark.expectDark(`back from the page of ${app}`);
  await dark.expectApp(`back from the page of ${app}`, app);
  await dark.watch.wake();
  await dark.tap(...row);
  await dark.backSwipe();
  await sleep(1000);
  await dark.backSwipe();
  await sleep(1000);
  await dark.expectApp(`out of ${app}`, '');
  await dark.expectDark(`out of ${app}`);
  await dark.watch.wake();
}

async function pagesThatStayLit(dark, watch) {
  await pageStaysLit(dark, 'WiFi', SET_UP_FROM_PHONE);
  await pageStaysLit(dark, 'Settings', WEB_DESKTOP_ROW);

  await dark.open('Settings');
  await dark.tap(...WEB_DESKTOP_ROW);
  await dark.expectStaysLit('no browser yet');
  await watch.hearEvents();                            // now one is there
  await dark.expectDark('a browser has connected');
}

// The page of the web server shows a PIN for as long as somebody could type it.
async function serverSwitchedOffAndOn(dark, watch) {
  const OFF_MS = 6000;
  await dark.open('Settings');
  await dark.tap(...WEB_DESKTOP_ROW);
  await dark.expectStaysLit('the server is on, without a browser');
  await watch.call('POST', '/api/_dev/server', { off_ms: OFF_MS });
  await sleep(OFF_MS + 1500);
  dark.check('while the server was off: it went dark', (await dark.display()).dark, 'it is lit');

  await watch.wake();
  await Promise.all([watch.tap(...WEB_DESKTOP_SWITCH), watch.tap(...WEB_DESKTOP_SWITCH)]);     // off, and nobody hears more
  await sleep(1500);
  await dark.expectStaysLit('its switch turned it on again');
}

async function setUpFromThePhone(dark, watch) {
  await dark.open('WiFi');
  await dark.tap(...SET_UP_FROM_PHONE);
  await dark.expectStaysLit('the phone has not answered');
  await watch.call('POST', '/prov/connect', { ssid: 'Home', pass: 'correct horse' });
  await dark.expectDark('the watch has joined the network of the phone');
  await watch.wake();
  await dark.backSwipe();
  await sleep(1000);

  await watch.call('POST', '/api/_dev/refuse', { resource: 'Wi-Fi setup' });
  await dark.tap(...SET_UP_FROM_PHONE);
  await dark.expectDark('the setup did not start');
  await dark.expectApp('the setup did not start', 'WiFi');
}
async function timeoutAfterWhatKeptItLit(dark, watch) {
  const LONG_S = 5, longerThanThat = () => sleep((LONG_S + 1) * 1000);
  await dark.settings({ screen_timeout_s: LONG_S });
  await dark.open('WiFi');
  await dark.tap(...SET_UP_FROM_PHONE);
  await longerThanThat();
  await watch.call('POST', '/prov/connect', { ssid: 'Home', pass: 'correct horse' });
  await dark.expectWholeTimeout('the watch has joined the network', LONG_S);
  await watch.wake();
  await dark.backSwipe();
  await sleep(1000);
  await dark.backSwipe();
  await dark.expectApp('WiFi is left', '');

  await dark.open('Settings');
  await dark.tap(...WEB_DESKTOP_ROW);
  await longerThanThat();
  await watch.hearEvents();
  await dark.expectWholeTimeout('a browser has connected', LONG_S);
}


async function questionOfTheNfcReader(dark, watch) {
  await dark.open('Stopwatch');
  for (const [answer, button] of [['Close', NFC_CLOSE], ['Connect', NFC_CONNECT]]) {
    await dark.expectDark(`before a tag, ${answer}`);
    await watch.call('POST', '/api/_dev/nfc', { wifi: 'Home' });
    await dark.expectLitAtOnce(`a tag asks, ${answer}`);
    await dark.expectStaysLit(`until the answer ${answer}`);
    await dark.tap(...button);
    await dark.expectDark(`after ${answer}`);
  }
  await dark.expectMessage('how it went with the network', 20);
  await dark.expectLitAtOnce('how it went with the network');
  await dark.expectDark('nobody answers that');
  await dark.expectMessage('nobody answers that', 1);
}

// An alarm in the next minute, or the one after when that is too close.
async function alarmInTheDark(onWatchThatHas) {
  const due = new Date(Date.now() + 80_000);
  const alarms = [{ flags: 3, hour: due.getHours(), minute: due.getMinutes(), days: 0 }];
  await onWatchThatHas({ alarms, screen_timeout_s: TIMEOUT_S }, async (dark) => {
    await dark.open('Stopwatch');
    await dark.expectDark('before the alarm');
    while (Date.now() < due.setSeconds(0, 0) - 1000) await sleep(500);
    dark.check('before the alarm: still dark', (await dark.display()).dark, 'it is lit');
    await sleep(3000);
    await dark.expectLitAtOnce('the alarm rings');
    dark.check('the alarm rings: its page is there', !(await dark.isBlack('alarm')), 'the screen is black');
    await dark.expectStaysLit('while it rings');
    await dark.expectApp('while it rings', 'Stopwatch');
    await dark.expectMessage('nobody heard it', 90);
    await dark.expectDark('nobody heard it');
    await dark.expectMessage('nobody heard it, later', 1);
  });
}

export const LIT_SCENES = { whatHasToBeSeen, appsThatStayLit, pagesThatStayLit, serverSwitchedOffAndOn,
  setUpFromThePhone, timeoutAfterWhatKeptItLit, questionOfTheNfcReader };
export const LIT_SCENES_WITH_SETTINGS = { alarmInTheDark };
