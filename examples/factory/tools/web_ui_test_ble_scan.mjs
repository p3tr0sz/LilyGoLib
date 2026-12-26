// Scanners, with its Bluetooth page open: what it says when a scan fails, hears nothing, or is ended by an app on the watch.
// Only the mock can choose that (POST /api/_dev/ble-scan).
export async function testBluetoothScanEnds({ call, check, click, js, waitFor, shot }) {
  const page = () => js(`return {
    status: document.querySelector('.scanners .toolbar > span.muted')?.textContent ?? null,
    text: document.querySelector('.scanners .empty')?.textContent ?? null,
    rows: document.querySelectorAll('.ble-list .scan-row').length,
  };`);
  const scan = async (how) => {
    await call('POST', '/api/_dev/ble-scan', how);
    await click('.scanners .btn.primary');
    await waitFor(`!document.querySelector('.scanners .btn.primary').disabled`, 6000);
    return page();
  };

  const canChoose = (await call('POST', '/api/_dev/ble-scan', { outcome: 'complete' })).ok;
  const isMock = (await (await call('GET', '/api/caps')).json()).fw.endsWith('web.mock');
  if (isMock) check('the mock lets a test choose how a Bluetooth scan ends', canChoose);
  else if (!canChoose) console.log('  Bluetooth scan that fails, is stopped or hears nothing: /api/_dev/ble-scan absent (simulator, watch) — skipped');
  if (!canChoose) return;

  const before = await page();
  const failed = await scan({ outcome: 'failed' });
  check('a Bluetooth scan that fails says so and still shows the list before it',
    failed.status.startsWith(`Scan failed · showing ${before.rows} from `) && failed.rows === before.rows, failed);
  await shot('16-scanners-failed');
  const stopped = await scan({ outcome: 'stopped' });
  check('...so does one that an app on the watch ended',
    stopped.status.startsWith(`Scan ended by an app on the watch · showing ${before.rows} from `) && stopped.rows === before.rows, stopped);
  await shot('16-scanners-stopped');
  const empty = await scan({ outcome: 'complete', empty: true });
  check('...and one that hears nothing is a good scan', empty.status.startsWith('0 found · ') && empty.text === 'Nothing found.', empty);
  await shot('16-scanners-nothing');
  const failedAgain = await scan({ outcome: 'failed' });
  check('...with no list to show, a scan that fails does not say that nothing was found',
    failedAgain.status === 'Scan failed' && failedAgain.text === 'The scan failed. Try again.', failedAgain);
  await shot('16-scanners-failed-without-list');
  const again = await scan({ outcome: 'complete' });
  check('...and the next good scan lists its devices', again.status.startsWith(`${again.rows} found · `) && again.rows >= 3, again);
}
