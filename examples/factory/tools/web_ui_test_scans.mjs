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
