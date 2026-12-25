// The memory graph on a canvas: the largest block as a filled area, free memory as a line over it, and a dashed line
// at what Bluetooth needs. Pointing at it tells the figures of that time.
import { h } from '../../js/ui.js';
import { cssVar, fit } from '../../js/chart.js';
import { columnAge } from './memory_graph.js';
import { BLUETOOTH_KB, TEXT, age, lowest } from './memory_words.js';

const LINE = 2;

// [{from, to, kb}]: stretches of columns with the same figure, gaps left out.
export function stretches(columns, figure) {
  const found = [];
  columns.forEach((column, i) => {
    if (!column) return;
    const last = found.at(-1);
    if (last && last.to === i && last.kb === column[figure]) last.to = i + 1;
    else found.push({ from: i, to: i + 1, kb: column[figure] });
  });
  return found;
}

function drawArea(g, graph, x, y, accent, d) {
  g.fillStyle = accent;
  for (const { from, to, kb } of stretches(graph.columns, 'largest')) {
    g.globalAlpha = 0.35;
    g.fillRect(x(from), y(kb), x(to) - x(from), y(0) - y(kb));
    g.globalAlpha = 1;
    g.fillRect(x(from), y(kb), x(to) - x(from), LINE * d);
  }
}

function drawLine(g, graph, x, y, color, d) {
  let last = null;
  g.strokeStyle = color;
  g.lineWidth = LINE * d;
  g.beginPath();
  for (const stretch of stretches(graph.columns, 'free')) {
    if (last?.to === stretch.from) g.lineTo(x(stretch.from), y(stretch.kb)); else g.moveTo(x(stretch.from), y(stretch.kb));
    g.lineTo(x(stretch.to), y(stretch.kb));
    last = stretch;
  }
  g.stroke();
}

function drawRuler(g, graph, y, w, d) {
  g.strokeStyle = cssVar('--line') || '#333';
  g.lineWidth = d;
  g.beginPath();
  for (const kb of [0, graph.top / 2, graph.top]) { g.moveTo(0, y(kb)); g.lineTo(w, y(kb)); }
  g.stroke();
  g.strokeStyle = cssVar('--text-2') || '#a0a0a0';
  g.setLineDash([6 * d, 6 * d]);
  g.beginPath(); g.moveTo(0, y(BLUETOOTH_KB)); g.lineTo(w, y(BLUETOOTH_KB)); g.stroke();
  g.setLineDash([]);
}

function draw(canvas, graph, pointedAt) {
  const { g, w, h: height, d } = fit(canvas);
  const x = (column) => Math.round(column * w / graph.columns.length);
  const y = (kb) => Math.round((height - 2 * d) - (height - 6 * d) * kb / graph.top);
  g.clearRect(0, 0, w, height);
  drawRuler(g, graph, y, w, d);
  drawArea(g, graph, x, y, cssVar('--accent') || '#00d4aa', d);
  drawLine(g, graph, x, y, cssVar('--text') || '#fff', d);
  if (pointedAt === null) return;
  g.fillStyle = cssVar('--text-2') || '#a0a0a0';
  g.fillRect(x(pointedAt + 0.5), 0, d, height);
}

const figures = (column) => (column ? `${column.free} KB ${TEXT.free}, ${column.largest} KB ${TEXT.largest}`
  : 'the watch slept or was off');

// {el, show(graph), redraw()}
export function memoryChart() {
  let graph = null, pointedAt = null;
  const canvas = h('canvas', { class: 'chart mem-chart', role: 'img' });
  const top = h('span', {}), start = h('span', {}), pointed = h('span', { class: 'mem-pointed', 'aria-hidden': 'true' });
  const redraw = () => { if (graph) draw(canvas, graph, pointedAt); };
  const point = (column) => {
    pointedAt = column;
    pointed.textContent = column === null ? '' : `${age(columnAge(graph, column))}: ${figures(graph.columns[column])}`;
    redraw();
  };
  canvas.addEventListener('pointermove', (e) => {
    if (!graph) return;
    const box = canvas.getBoundingClientRect(), { length } = graph.columns;
    point(Math.min(length - 1, Math.max(0, Math.floor((e.clientX - box.left) / box.width * length))));
  });
  canvas.addEventListener('pointerleave', () => { if (graph) point(null); });
  const none = h('p', { class: 'mem-none' }, TEXT.noHistory);
  const el = h('div', {},
    h('div', { class: 'mem-axis' }, top, pointed),
    h('div', { class: 'mem-plot' }, canvas, none),
    h('div', { class: 'mem-axis' }, start, h('span', {}, 'now')));
  return {
    el,
    redraw,
    show(next) {
      graph = next;
      top.textContent = `${graph.top} KB`;
      start.textContent = `${graph.hours} h ago`;
      none.hidden = !!graph.lowest;
      canvas.setAttribute('aria-label', `Memory of the last ${graph.hours} h. ${lowest(graph)}`);
      point(pointedAt);
    },
  };
}
