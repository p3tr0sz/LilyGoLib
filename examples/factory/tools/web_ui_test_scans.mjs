// Scanners, with its Wi-Fi or its Bluetooth page open: what it says when a scan fails, finds nothing, or is ended by an app
// on the watch. Only the mock can choose all of that (POST /api/_dev/wifi-scan and /api/_dev/ble-scan).
const KINDS = {
  wifi: { name: 'Wi-Fi', hook: '/api/_dev/wifi-scan', picture: '16-scanners-wifi' },
  ble: { name: 'Bluetooth', hook: '/api/_dev/ble-scan', picture: '16-scanners' },
};

export async function testScanEnds({ call, check, click, js, waitFor, shot }, id) {
  const { name, hook, picture } = KINDS[id];
  const page = () => js(`return {
    status: document.querySelector('.scanners .toolbar > span.muted')?.textContent ?? null,
    text: document.querySelector('.scanners .empty')?.textContent ?? null,
    rows: document.querySelectorAll('.${id}-list .scan-row').length,
  };`);
  const scan = async (how) => {
    await call('POST', hook, how);
    await click('.scanners .btn.primary');
    await waitFor(`!document.querySelector('.scanners .btn.primary').disabled`, 6000);
    return page();
  };

  const canChoose = (await call('POST', hook, { outcome: 'stopped' })).ok;
  const isMock = (await (await call('GET', '/api/caps')).json()).fw.endsWith('web.mock');
  if (isMock) check(`the mock lets a test choose how a ${name} scan ends`, canChoose);
  else if (!canChoose) console.log(`  ${name} scan that fails, is stopped or finds nothing: ${hook} absent or without "stopped" (simulator, watch) — skipped`);
  if (!canChoose) return;

  const before = await page();
  const failed = await scan({ outcome: 'failed' });
  check(`a ${name} scan that fails says so and still shows the list before it`,
    failed.status.startsWith(`Scan failed · showing ${before.rows} from `) && before.rows > 0 && failed.rows === before.rows, failed);
  await shot(`${picture}-failed`);
  const stopped = await scan({ outcome: 'stopped' });
  check('...so does one that an app on the watch ended',
    stopped.status.startsWith(`Scan ended by an app on the watch · showing ${before.rows} from `) && stopped.rows === before.rows, stopped);
  await shot(`${picture}-stopped`);
  const empty = await scan({ outcome: 'complete', empty: true });
  check('...and one that finds nothing is a good scan', empty.status.startsWith('0 found · ') && empty.text === 'Nothing found.', empty);
  await shot(`${picture}-nothing`);
  const failedAgain = await scan({ outcome: 'failed' });
  check('...with no list to show, a scan that fails does not say that nothing was found',
    failedAgain.status === 'Scan failed' && failedAgain.text === 'The scan failed. Try again.', failedAgain);
  await shot(`${picture}-failed-without-list`);
  const again = await scan({ outcome: 'complete' });
  check('...and the next good scan has a list again', again.status.startsWith(`${again.rows} found · `) && again.rows >= 3, again);
}

// Net Tools asks again while its scan runs, and says how it ended.
export async function testChannelScanEnds({ call, check, go, js, waitFor, shot }) {
  if (!(await call('POST', KINDS.wifi.hook, { outcome: 'stopped' })).ok) {
    return console.log('  channel scan that fails or is stopped: only the mock can choose it — skipped');
  }
  const TEXT = `(document.querySelector('.wifitools h3 .muted')?.textContent ?? '')`;
  const bars = () => js(`return document.querySelectorAll('.wifitools .chanbar').length;`);
  const hasEnded = async () => {
    for (let i = 0; i < 50 && (await (await call('GET', '/api/net/channels')).json()).scanning; i++) await new Promise((x) => setTimeout(x, 100));
  };
  // Without the page first, so that it does not take the chosen scan before it is opened again.
  const openWith = async (how, expected, mayEnd = hasEnded) => {
    await go('');
    await hasEnded();
    await call('POST', KINDS.wifi.hook, how);
    await go('#app=wifitools');
    await mayEnd();
    return { isSo: await waitFor(`${expected}.test(${TEXT})`, 5000), text: await js(`return ${TEXT};`), bars: await bars() };
  };
  let page = await openWith({ outcome: 'complete' }, '/^best: \\d+$/');
  check('the channel overview says the best channel when its scan has ended', page.isSo && page.bars === 13, page);
  page = await openWith({ outcome: 'stopped' }, '/^An app on the watch ended the scan\\. Before it, best: \\d+$/');
  check('...that an app ended the scan, with the channels from before', page.isSo && page.bars === 13, page);
  page = await openWith({ outcome: 'failed' }, '/^The scan failed\\. Before it, best: \\d+$/');
  check('...that the scan failed, with the channels from before', page.isSo && page.bars === 13, page);
  await shot('20-wifitools-failed');
  await openWith({ outcome: 'complete', empty: true }, '/^best: \\d+$/');
  page = await openWith({ outcome: 'failed' }, '/^Scanning…$/', async () => {});
  check('...that it scans, when there is nothing to show yet', page.isSo, page);
  check('...and then only that it failed: it has asked again', await waitFor(`${TEXT} === 'The scan failed.'`, 5000), await js(`return ${TEXT};`));
}
