// The mock device's firmware update (docs/web-api.md, Firmware update): two slots, of which only their names exist. An upload
// changes nothing about what starts next; a commit or a roll-back changes places, as the restart of the watch does.
const LARGEST = 4 * 1024 * 1024, HEADER = 24, FIRST_BYTE = 0xe9;

export function createMockOta(publish, log) {
  let running = 'app0', spare = 'app1';
  let state = 'idle', error = null, progress = { done: 0, total: 0 };
  let hasUpload = false, refusesNext = false;

  const status = () => ({ slot: running, other_slot: spare, state, progress, error, can_rollback: !hasUpload });
  const tell = () => publish('ota', status());

  function refused(code, status_, text) {
    error = text;
    tell();
    return { status: status_, code, text };
  }

  // null, or why not.
  function upload(data) {
    if (data[0] !== FIRST_BYTE) return refused('bad_image', 400, 'the file is not a firmware image');
    if (data.length > LARGEST) return refused('too_large', 413, 'the image does not fit the spare slot');
    hasUpload = true;
    error = null; state = 'writing'; progress = { done: 0, total: data.length };
    tell();
    progress = { done: data.length, total: data.length };
    if (data.length < HEADER) { state = 'error'; return refused('bad_image', 400, 'the image did not verify'); }
    state = 'ready';
    tell();
    log(`[ota] wrote ${data.length} B to ${spare}`);
    return null;
  }

  function changePlaces() {
    if (refusesNext) {
      refusesNext = false;
      return refused('internal', 500, 'the other firmware could not be chosen; the watch keeps the one it runs');
    }
    [running, spare] = [spare, running];
    state = 'idle'; error = null; progress = { done: 0, total: 0 }; hasUpload = false;
    log(`[ota] the watch would restart now, into ${running}`);
    tell();
    return null;
  }

  const conflict = (text) => ({ status: 409, code: 'conflict', text });
  return {
    status, upload,
    commit: () => (state === 'ready' ? changePlaces() : conflict('upload a firmware image first')),
    rollBack: () => (hasUpload ? conflict('nothing good to roll back to') : changePlaces()),
    refuseNext: () => { refusesNext = true; },
  };
}
