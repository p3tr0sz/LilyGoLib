// NFC: read tags held to the watch, see their records, and keep them on the card.
import { h, icon, toast, errorText, fmtTime } from '../../js/ui.js';

const KIND = { text: 'Text', uri: 'Link', wifi: 'Wi-Fi', other: 'Other' };

export function mount(el, ctx) {
  const { api, events } = ctx;
  const secs = h('select', { class: 'field', style: { width: 'auto' }, 'aria-label': 'Scan for' },
    [10, 20, 30, 60].map((s) => h('option', { value: s, selected: s === 20 }, `${s} s`)));
  const scanBtn = h('button', { class: 'btn primary', onclick: toggle });
  const status = h('span', { class: 'muted' });
  const card = h('div', { class: 'panel nfc-tag' });
  const hist = h('div', {});
  el.append(h('div', { class: 'app' },
    h('div', { class: 'toolbar' }, scanBtn, secs, status),
    h('div', { class: 'tool' }, card, h('div', { class: 'panel' }, h('h3', {}, 'Read this session'), hist))));

  let scanning = false, until = 0, tick = null, last = null, alive = true;
  const seen = [];

  function renderScan() {
    scanBtn.replaceChildren(icon(scanning ? 'stop' : 'nfc'), scanning ? 'Stop' : 'Scan');
    scanBtn.classList.toggle('primary', !scanning);
    secs.disabled = scanning;
    if (scanning) {
      const left = Math.max(0, Math.ceil((until - Date.now()) / 1000));
      status.textContent = until ? `Hold a tag to the watch… ${left} s` : 'Hold a tag to the watch…';
    } else status.textContent = '';
  }
  function setScanning(on, seconds) {
    scanning = on;
    until = on && seconds ? Date.now() + seconds * 1000 : 0;
    clearInterval(tick);
    if (on) tick = setInterval(renderScan, 500);
    renderScan();
  }

  // Saved the way the watch's NFC app saves a read, into the same /nfc catalog, so
  // the watch's NFC Card app lists it: <name>.txt is the dump, and a tag with a
  // link or text also gets <name>.replay, the one line NFC Card can re-emit. (A
  // Wi-Fi record arrives here without its password, so it can't be replayed.)
  const NFC_DIR = '/sd/nfc';
  const baseName = (uid) => `nfc_${(uid || '').replace(/[^0-9a-f]/gi, '').toUpperCase() || 'tag'}`;
  const oneLine = (s) => String(s ?? '').replace(/[\r\n]+/g, ' ');
  function dumpText(tag) {
    const p = (n) => String(n).padStart(2, '0');
    const d = tag.ts ? new Date(tag.ts * 1000) : null;
    const recs = tag.ndef || [];
    const lines = ['NFC capture'];
    if (d) lines.push(`time: ${d.getFullYear()}-${p(d.getMonth() + 1)}-${p(d.getDate())} ${p(d.getHours())}:${p(d.getMinutes())}:${p(d.getSeconds())}`);
    lines.push(`uid: ${tag.uid}`, `card: ${tag.type || '--'}`, `ndef: ${recs.length ? `${recs.length} record${recs.length > 1 ? 's' : ''}` : 'none'}`);
    recs.forEach((r, i) => lines.push(`record ${i + 1}: ${KIND[r.kind] || r.kind}`, `  value: ${oneLine(r.value)}`));
    return lines.join('\r\n') + '\r\n';
  }
  function replayLine(tag) {
    for (const r of tag.ndef || []) {
      if (!r.value) continue;
      if (r.kind === 'uri') return `URL|${oneLine(r.value)}`;
      if (r.kind === 'text') return `TEXT|${oneLine(r.value)}`;
    }
    // No replayable record: fall back to the UID so the watch's NFC Card app can
    // re-present it (NFC-A, 4/7/10 bytes; works only on UID-only readers).
    const bytes = (tag.uid || '').match(/[0-9a-f]{2}/gi) || [];
    if (bytes.length === 4 || bytes.length === 7 || bytes.length === 10) {
      return `UID|${bytes.join(' ').toUpperCase()}`;
    }
    return null;
  }
  function renderTag() {
    if (!last) {
      card.replaceChildren(h('h3', {}, 'Tag'), h('div', { class: 'muted' }, 'No tag read yet. Press Scan, then hold a tag to the back of the watch.'));
      return;
    }
    const recs = last.ndef || [];
    card.replaceChildren(
      h('div', { style: { display: 'flex', alignItems: 'center', gap: '10px', flexWrap: 'wrap' } },
        h('h3', { style: { margin: 0, flex: 1 } }, 'Tag'),
        h('button', { class: 'btn', onclick: () => save(last) }, icon('save'), 'Save')),
      h('div', { class: 'uid', title: 'UID' }, last.uid),
      h('div', { class: 'muted' }, `${last.type || 'Unknown type'} · ${fmtTime(last.ts)}`),
      recs.length ? h('table', { class: 'tbl', style: { marginTop: '10px' } },
        h('thead', {}, h('tr', {}, h('th', {}, 'Record'), h('th', {}, 'Value'))),
        h('tbody', {}, recs.map((r) => h('tr', {}, h('td', {}, KIND[r.kind] || r.kind),
          h('td', { style: { wordBreak: 'break-all' } }, r.kind === 'uri' && /^https?:\/\//i.test(r.value)
            ? h('a', { href: r.value, target: '_blank', rel: 'noopener' }, r.value) : r.value)))))
        : h('div', { class: 'muted', style: { marginTop: '10px' } }, 'No NDEF records.'));
  }
  function renderHist() {
    hist.replaceChildren(...(seen.length ? seen.map((t) => h('div', { class: 'note' },
      h('span', { class: 'mono' }, t.uid), h('span', { class: 'muted' }, t.type || ''), h('span', { class: 'when' }, fmtTime(t.ts))))
      : [h('div', { class: 'muted' }, 'Nothing yet.')]));
  }

  async function save(tag) {
    const path = `${NFC_DIR}/${baseName(tag.uid)}.txt`;
    try {
      await api.writeText(path, dumpText(tag));
      const replay = replayLine(tag);
      if (replay) {
        await api.writeText(`${NFC_DIR}/${baseName(tag.uid)}.replay`, replay + '\r\n');
        await api.writeText(`${NFC_DIR}/_last.replay`, replay + '\r\n');
      }
      toast(`Saved ${path}`);
    }
    catch (e) { toast(errorText(e), 'error'); }
  }

  async function toggle() {
    scanBtn.disabled = true;
    try {
      if (scanning) { await api.nfcStop(); setScanning(false); }
      else { const s = Number(secs.value); await api.nfcScan(s); setScanning(true, s); }
    } catch (e) { toast(errorText(e, 'NFC'), 'error'); }
    finally { scanBtn.disabled = false; }
  }

  const offs = [
    events.on('nfc.tag', (t) => { if (!alive) return; last = t; seen.unshift(t); if (seen.length > 50) seen.pop(); renderTag(); renderHist(); }),
    events.on('nfc.state', (d) => { if (alive && !d.scanning) setScanning(false); else if (alive && d.scanning && !scanning) setScanning(true); }),
  ];
  setScanning(false);
  renderTag();
  renderHist();
  api.nfc().then((s) => { if (!alive) return; last = s.last || null; renderTag(); if (s.scanning) setScanning(true); }).catch(() => {});
  return { unmount() { alive = false; clearInterval(tick); offs.forEach((f) => f()); } };
}
