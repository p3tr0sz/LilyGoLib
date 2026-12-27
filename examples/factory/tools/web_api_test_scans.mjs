// The part of web_api_test.mjs about how a scan of the desktop ends, Wi-Fi or Bluetooth. POST /api/_dev/wifi-scan and
// /api/_dev/ble-scan choose it: the mock has both, the simulator the first, without "stopped", which there needs an app that
// pauses the scans (web_api_test_quiet_app.mjs). The watch's own code for it has host tests.
export async function testScanEnds({ call, check, msgs, waitMsg, isMock, hook, route, topic, list }) {
  const choose = async (how) => (await call('POST', hook, how)).status === 200;
  const scan = async () => {
    const from = msgs.length;
    await call('POST', route, topic === 'ble.scan' ? { seconds: 1 } : {});
    return (await waitMsg((m) => msgs.indexOf(m) >= from && m.t === topic && m.d.scanning === false, 5000))?.d;
  };
  const canChoose = await choose({ outcome: 'complete' });
  if (isMock) check(`${topic}: the mock lets a test choose how a scan ends`, canChoose);
  if (!canChoose) return console.log(`${topic} that fails, is stopped or finds nothing: ${hook} absent — skipped`);

  check(`${topic}: an unknown end is refused`, !await choose({ outcome: 'maybe' }) && !await choose({ outcome: 'complete', empty: 'yes' }));
  const before = await scan();
  const keeps = (after, outcome) => after?.outcome === outcome && after.ts === before.ts && after[list].length === before[list].length;
  await choose({ outcome: 'failed' });
  const failed = await scan();
  check(`${topic}: a scan that fails says so and keeps the last result`, before?.[list].length > 0 && keeps(failed, 'failed'), failed);
  if (await choose({ outcome: 'stopped' })) {
    const stopped = await scan();
    check(`${topic}: a scan that an app on the watch ends says so and keeps the last result`, keeps(stopped, 'stopped'), stopped);
  } else {
    check(`${topic}: only the simulator cannot choose a scan that is stopped`, !isMock);
  }
  await choose({ outcome: 'complete', empty: true });
  const empty = await scan();
  check(`${topic}: a scan that finds nothing is a complete one with an empty list`,
    empty?.outcome === 'complete' && empty.ts >= before.ts && empty[list].length === 0, empty);
  const again = await scan();
  check(`${topic}: ...and the next one has a list again`, again?.outcome === 'complete' && again[list].length === before[list].length, again);
}
