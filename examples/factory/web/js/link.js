// The connection to the watch as the desktop shows it: the dot in the bar, and the banner that says why it is gone.
import { events } from './api.js';
import { h } from './ui.js';

const SHORT_DROP_MS = 3000;     // not worth a banner

const BACK = 'Reconnecting when it closes…';
// What the watch says just before it drops the connection: a note for the tray, and the text of the banner.
const PAUSES = {
  'system.wifi.pausing': (app, by) => ({
    title: 'Wi-Fi paused',
    note: by === 'Bluetooth' ? `${app} on the watch needs Bluetooth, so its Wi-Fi is off.` : `${app} on the watch has turned Wi-Fi off.`,
    banner: `Wi-Fi is paused while ${app} is open on the watch. ${BACK}`,
  }),
  'system.desktop.pausing': (app) => ({
    title: 'Desktop paused',
    note: `${app} on the watch has taken the desktop off the network.`,
    banner: `The desktop is paused while ${app} is open on the watch. ${BACK}`,
  }),
};

// Shows it from now on; the answer ends it. `note(title, text, kind)` puts a note into the tray.
export function showLink({ desk, dot, note }) {
  let banner = null, reason = '', timer = null;

  const hide = () => { banner?.remove(); banner = null; };
  const show = (text, button = null) => {
    hide();
    banner = h('div', { class: 'banner' }, h('span', {}, text), button);
    desk.append(banner);
  };
  const stopWaiting = () => { clearTimeout(timer); timer = null; };

  // The first drop counts: the tries after it change nothing until one succeeds.
  function gone() {
    if (reason) { stopWaiting(); show(reason); }
    else if (!timer && !banner) timer = setTimeout(() => show('Reconnecting to the watch…'), SHORT_DROP_MS);
  }
  function back() {
    stopWaiting();
    hide();
    reason = '';
  }
  function seatLost() {
    back();
    note('Desktop moved', 'The desktop was opened in another tab or browser.', 'warn');
    show('The desktop is open in another tab or browser.',
      h('button', { class: 'btn primary', onclick: () => { hide(); events.reconnect(); } }, 'Use here'));
  }
  function onStatus(status) {
    dot.className = `link-dot ${status === 'open' ? 'on' : status === 'connecting' ? '' : 'off'}`;
    if (status === 'closed') gone();
    else if (status === 'open') back();
    else if (status === 'seat-lost') seatLost();
  }
  const onPausing = (describe) => (d) => {
    const pause = describe(d?.app || d?.by || 'an app', d?.by);
    reason = pause.banner;
    note(pause.title, `${pause.note} The desktop reconnects when it closes.`, 'warn');
  };

  const offs = Object.entries(PAUSES).map(([topic, describe]) => events.on(topic, onPausing(describe)));
  offs.push(events.onStatus(onStatus));
  return () => { offs.forEach((off) => off()); back(); };
}
