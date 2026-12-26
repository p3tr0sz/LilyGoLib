// The part of web_api_test.mjs about the firmware update. It commits, so against a watch it is skipped: that would start what
// it uploaded. On the mock and the simulator a restart only changes the names of the two slots.
export async function testFirmwareUpdate({ call, check, isWatch }) {
  console.log('ota');
  const status = async () => (await call('GET', '/api/ota')).json;
  const upload = (bytes) => call('POST', '/api/ota/upload', bytes, { raw: true });
  const post = (what) => call('POST', `/api/ota/${what}`, {});
  const image = (size) => { const bytes = Buffer.alloc(size, 0xA5); bytes[0] = 0xE9; return bytes; };
  const until = async (isTrue) => { let s; for (let i = 0; i < 30 && !isTrue(s = await status()); i++) await new Promise((x) => setTimeout(x, 100)); return s; };

  const first = await status();
  check('GET /api/ota', typeof first?.slot === 'string' && typeof first.other_slot === 'string' && first.slot !== first.other_slot &&
    first.state === 'idle' && typeof first.can_rollback === 'boolean' && first.progress, first);
  check('ota commit with nothing uploaded: 409', (await post('commit')).status === 409);
  let r = await upload(Buffer.from('PK this is an archive'));
  let s = await status();
  check('ota upload of another kind of file: 400 bad_image, and nothing was touched',
    r.status === 400 && r.json?.error === 'bad_image' && s.state === 'idle' && s.can_rollback === first.can_rollback, { r: r.json, s });
  if (isWatch) return console.log('ota upload, commit and rollback: only on the mock and the simulator — skipped');

  r = await upload(image(4096));
  s = await status();
  check('POST /api/ota/upload', r.status === 200 && r.json?.size === 4096, r.json);
  check('ota ready after upload, and the watch still runs the same slot', s.state === 'ready' && s.slot === first.slot && s.error === null, s);
  check('...what the other slot held is gone, so there is no roll-back to it', s.can_rollback === false && (await post('rollback')).status === 409, s);
  r = await upload(image(3));
  s = await status();
  check('ota upload a too-small image: 400 bad_image', r.status === 400 && r.json?.error === 'bad_image' && s.state === 'error', { r: r.json, s });
  check('...it cannot be committed: 409', (await post('commit')).status === 409);

  check('ota re-upload to ready', (await upload(image(4096))).status === 200 && (await status()).state === 'ready');
  if ((await call('POST', '/api/_dev/refuse', { resource: 'Firmware slot' })).status === 200) {
    r = await post('commit');
    await new Promise((x) => setTimeout(x, 300));
    s = await status();
    check('a commit the flash refuses says so, and the watch does not restart',
      r.status === 500 && /keeps the one it runs/.test(r.json?.message) && s.slot === first.slot && s.state === 'ready' && s.error, { r: r.json, s });
  }
  r = await post('commit');
  s = await until((now) => now.slot === first.other_slot);
  check('POST /api/ota/commit: after the restart the watch runs the new slot',
    r.status === 200 && r.json?.ok && s.slot === first.other_slot && s.state === 'idle' && s.error === null, { r: r.json, s });
  check('...a second commit has nothing to commit: 409', (await post('commit')).status === 409);
  r = await post('rollback');
  s = await until((now) => now.slot === first.slot);
  check('POST /api/ota/rollback: back to the first slot', r.status === 200 && s.slot === first.slot, { r: r.json, s });
}
