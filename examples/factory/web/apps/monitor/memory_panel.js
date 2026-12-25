// The memory part of the Monitor: free memory inside the chip over the last day, requests that got none, and what
// each app leaves behind. All of it from GET /api/memory (docs/web-api.md, "Memory").
import { h, errorText } from '../../js/ui.js';
import { toolApp } from '../../js/toolapp.js';
import { wholeAnswer } from './memory_answer.js';
import { memoryChart } from './memory_chart.js';
import { memoryGraph } from './memory_graph.js';
import { TEXT, age, amount, change, failureAge, lowest, notRecorded, taskName, worstFirst } from './memory_words.js';

const EVERY_MS = 10000;          // the watch adds a sample every minute

const cell = (text, cls = '') => h('td', { class: cls }, text);
const number = (text, cls = '') => cell(text, `num ${cls}`);
const table = (heads, rows) => h('div', { class: 'mem-table' }, h('table', { class: 'tbl' },
  h('thead', {}, h('tr', {}, heads.map(([title, cls]) => h('th', { class: cls || '' }, title)))), h('tbody', {}, rows)));

function failureRow(failure, uptimeS) {
  return h('tr', {}, number(amount(failure.size)), cell(taskName(failure) || '–'), cell(failure.app || 'none'),
    number(age(failureAge(uptimeS, failure.uptime_ms))),
    number(`${amount(failure.free)}, ${amount(failure.largest)} ${TEXT.largest}`, 'hide-sm'));
}

function failuresView({ failures, dropped, uptime_s: uptimeS }) {
  if (!failures.length && !dropped) return [h('p', {}, TEXT.noFailures)];
  return [h('p', { class: 'muted' }, TEXT.failuresHelp), dropped ? h('p', {}, notRecorded(dropped)) : null,
    failures.length ? table([['Asked for'], ['Task'], ['Open app'], ['When'], ['Free soon after', 'hide-sm']],
      [...failures].reverse().map((failure) => failureRow(failure, uptimeS))) : null];
}

function appRow(app) {
  const measured = (bytes) => (app.counted ? change(bytes) : '–');
  return h('tr', {}, cell(app.app), number(measured(app.worst_free)), number(measured(app.worst_largest)),
    number(measured(app.last_free), 'hide-sm'),
    number(app.counted ? `${app.opens}, ${app.counted} measured` : `${app.opens}, not measured yet`),
    number(String(app.refusals), 'hide-sm'));
}

function appsView({ apps }) {
  if (!apps.length) return [h('p', {}, TEXT.noApps)];
  return [h('p', { class: 'muted' }, TEXT.appsHelp),
    table([['App'], ['Free'], ['Largest piece'], ['Free, last time', 'hide-sm'], ['Opened'], ['Refused', 'hide-sm']],
      worstFirst(apps).map(appRow))];
}

const trouble = (e) => (e.code === 'busy' ? TEXT.busy : `${errorText(e)} Trying again.`);
const key = (mark, text) => h('span', {}, h('i', { class: mark }), text);

export function memoryPanel(api) {
  const free = h('b', {}, '–'), largest = h('b', {}, '–'), low = h('span', {}, '');
  const status = h('p', { role: 'status', class: 'mem-status' }, 'Loading…');
  const chart = memoryChart();
  const failures = h('div', { class: 'panel' }), apps = h('div', { class: 'panel' });
  const overview = h('div', { hidden: true },
    h('div', { class: 'stats' }, h('div', { class: 'stat-box' }, h('small', {}, 'Free'), free),
      h('div', { class: 'stat-box' }, h('small', {}, 'In one piece'), largest)),
    chart.el,
    h('div', { class: 'legend' }, key('mem-key-free', TEXT.free), key('mem-key-largest', TEXT.largest),
      key('mem-key-bluetooth', TEXT.bluetooth), low),
    h('p', { class: 'muted' }, TEXT.graphHelp));
  const lists = h('div', { class: 'grid2 mem-lists', hidden: true }, failures, apps);
  const el = h('section', { class: 'memory', 'aria-label': 'Memory' },
    h('div', { class: 'panel mem-overview' }, h('h3', {}, 'Memory inside the chip'), status, overview), lists);
  let memory = null, error = null;

  function draw() {
    const graph = memoryGraph(memory);
    overview.hidden = lists.hidden = false;
    free.textContent = amount(memory.free);
    largest.textContent = amount(memory.largest);
    low.textContent = graph.lowest ? lowest(graph) : '';
    chart.show(graph);
    failures.replaceChildren(h('h3', {}, TEXT.failures), ...failuresView(memory).filter(Boolean));
    apps.replaceChildren(h('h3', {}, TEXT.apps), ...appsView(memory));
  }

  const app = toolApp({
    name: 'Memory',
    // An error is something to show too, after every try: what is on the page stays, it was right a moment ago.
    read: () => api.memory().then(wholeAnswer)
      .then((next) => ({ memory: next, error: null }), (e) => ({ memory, error: e })),
    apply: (next) => { ({ memory, error } = next); },
    render() {
      status.textContent = error ? trouble(error) : memory ? '' : 'Loading…';
      if (!memory || error) return;
      // toolApp says nothing about an error in here.
      try { draw(); } catch (e) {
        console.warn(e);
        status.textContent = trouble(new Error('The answer of the watch cannot be shown.'));
      }
    },
    interval: EVERY_MS,
  });
  return { el, start: () => app.start(), redraw: chart.redraw, unmount: () => app.unmount() };
}
