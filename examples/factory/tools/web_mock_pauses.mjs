// The mock device while an app on the watch pauses the web desktop or Wi-Fi (docs/web-api.md, Test hooks): it tells the
// desktop and drops every connection. New ones get no answer at all, also later, like those to a watch that is off the
// network; the simulator refuses them. Apps do not open on the mock, so scans and audio do nothing here.
const AFTER_THE_ANSWER_MS = 50;
const SERVICES = ['background_scans', 'audio', 'web_desktop', 'wifi'];
const isListOfServices = (list) => Array.isArray(list) && list.every((name) => SERVICES.includes(name));

export function createMockPauses(server, publish) {
  const connections = new Set();
  let isPaused = false;
  const passOn = server.emit;
  server.emit = (name, ...args) => (name === 'connection' && isPaused ? args[0].on('error', () => {}) : passOn.call(server, name, ...args));
  server.on('connection', (socket) => {
    connections.add(socket);
    socket.on('close', () => connections.delete(socket));
  });

  function pause(services, open_ms) {
    if (services.includes('web_desktop')) publish('system.desktop.pausing', { app: 'Sample' });
    if (services.includes('wifi')) publish('system.wifi.pausing', { by: 'the open app', app: 'Sample' });
    if (!services.includes('web_desktop') && !services.includes('wifi')) return;
    isPaused = true;
    for (const socket of connections) socket.end();
    setTimeout(() => { isPaused = false; }, open_ms);
  }

  // false: a field is missing or out of range.
  function start(body) {
    const { services, open_ms } = body ?? {};
    if (!isListOfServices(services) || !Number.isInteger(open_ms) || open_ms < 1 || open_ms > 10000) return false;
    setTimeout(() => pause(services, open_ms), AFTER_THE_ANSWER_MS);
    return true;
  }
  return { start };
}
