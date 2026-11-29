// Движок рисования диаграмм в официальной графической нотации UML 2.5
const NS = 'http://www.w3.org/2000/svg';
let svg;

function initUml(w, h, frameTag, frameTitle) {
  svg = document.createElementNS(NS, 'svg');
  svg.setAttribute('width', w); svg.setAttribute('height', h);
  svg.setAttribute('viewBox', `0 0 ${w} ${h}`);
  document.body.appendChild(svg);
  const defs = el('defs', {});
  defs.innerHTML = `
    <marker id="open" viewBox="0 0 12 12" refX="11" refY="6" markerWidth="11" markerHeight="11" orient="auto">
      <path d="M1,1 L11,6 L1,11" fill="none" stroke="#222" stroke-width="1.5"/>
    </marker>
    <marker id="fill" viewBox="0 0 12 12" refX="11" refY="6" markerWidth="11" markerHeight="11" orient="auto">
      <path d="M1,1 L11,6 L1,11 Z" fill="#222"/>
    </marker>
    <marker id="tri" viewBox="0 0 16 16" refX="15" refY="8" markerWidth="15" markerHeight="15" orient="auto">
      <path d="M1,1 L15,8 L1,15 Z" fill="#fff" stroke="#222" stroke-width="1.5"/>
    </marker>`;
  svg.appendChild(defs);
  // Внешняя рамка UML
  el('rect', { x: 1, y: 1, width: w - 2, height: h - 2, fill: '#fff', stroke: '#444', 'stroke-width': 1.8 });
  if (frameTag) {
    const label = `${frameTag} ${frameTitle || ''}`.trim();
    const bw = Math.max(220, label.length * 8.4 + 34);
    el('path', { d: `M1,1 H${bw} V24 L${bw - 14},36 H1 Z`, fill: '#f8fafc', stroke: '#444', 'stroke-width': 1.5 });
    const t = el('text', { x: 12, y: 23, class: 'hdr' });
    const s1 = el('tspan', { 'font-weight': '700' }, t); s1.textContent = frameTag + ' ';
    const s2 = el('tspan', { 'font-weight': '400' }, t); s2.textContent = frameTitle || '';
  }
}

function el(tag, attrs, parent) {
  const e = document.createElementNS(NS, tag);
  for (const k in attrs) e.setAttribute(k, attrs[k]);
  (parent || svg).appendChild(e);
  return e;
}

function text(x, y, s, o = {}) {
  const lines = String(s).split('\n');
  const lh = o.lh || 16;
  const startY = y - ((lines.length - 1) * lh) / 2;
  lines.forEach((ln, i) => {
    const t = el('text', { x, y: startY + i * lh, class: o.cls || 'body', 'text-anchor': o.anchor || 'start' });
    t.textContent = ln;
  });
}

function link(d, o = {}) {
  const a = { d, fill: 'none', stroke: o.color || '#222', 'stroke-width': o.sw || 1.5 };
  if (o.dash) a['stroke-dasharray'] = '6 5';
  if (o.head) a['marker-end'] = `url(#${o.head})`;
  el('path', a);
  if (o.label) text(o.lx, o.ly, o.label, { cls: o.lcls || 'small', anchor: o.anchor || 'middle' });
}

// UML Актёр (человечек)
function actor(x, y, name, sub) {
  el('circle', { cx: x, cy: y - 24, r: 10, fill: '#fff', stroke: '#222', 'stroke-width': 1.6 });
  el('line', { x1: x, y1: y - 14, x2: x, y2: y + 10, stroke: '#222', 'stroke-width': 1.6 });
  el('line', { x1: x - 14, y1: y - 5, x2: x + 14, y2: y - 5, stroke: '#222', 'stroke-width': 1.6 });
  el('line', { x1: x, y1: y + 10, x2: x - 12, y2: y + 28, stroke: '#222', 'stroke-width': 1.6 });
  el('line', { x1: x, y1: y + 10, x2: x + 12, y2: y + 28, stroke: '#222', 'stroke-width': 1.6 });
  text(x, y + 46, name, { cls: 'nm', anchor: 'middle' });
  if (sub) text(x, y + 66, sub, { cls: 'small', anchor: 'middle' });
  return { x, y, l: x - 18, r: x + 18, t: y - 36, b: y + 54 };
}

// UML Use Case (овал)
function usecase(cx, cy, rx, ry, label) {
  el('ellipse', { cx, cy, rx, ry, fill: '#fff', stroke: '#222', 'stroke-width': 1.5 });
  text(cx, cy + 4, label, { cls: 'body', anchor: 'middle' });
  return { cx, cy, rx, ry, l: cx - rx, r: cx + rx, t: cy - ry, b: cy + ry };
}

// UML Action (скруглённый прямоугольник)
function action(x, y, w, h, label) {
  el('rect', { x, y, width: w, height: h, rx: 14, fill: '#fff', stroke: '#222', 'stroke-width': 1.5 });
  text(x + w / 2, y + h / 2 + 4, label, { cls: 'body', anchor: 'middle' });
  return { x, y, w, h, cx: x + w / 2, cy: y + h / 2, r: x + w, b: y + h };
}

// UML State (скруглённый прямоугольник с опциональным отсеком)
function stateBox(x, y, w, h, name, lines = []) {
  el('rect', { x, y, width: w, height: h, rx: 14, fill: '#fff', stroke: '#222', 'stroke-width': 1.6 });
  if (lines.length) {
    text(x + w / 2, y + 22, name, { cls: 'nm', anchor: 'middle' });
    el('line', { x1: x, y1: y + 32, x2: x + w, y2: y + 32, stroke: '#666', 'stroke-width': 1 });
    lines.forEach((ln, i) => text(x + 12, y + 50 + i * 18, ln, { cls: 'small' }));
  } else {
    text(x + w / 2, y + h / 2 + 5, name, { cls: 'nm', anchor: 'middle' });
  }
  return { x, y, w, h, cx: x + w / 2, cy: y + h / 2, r: x + w, b: y + h };
}

function startDot(x, y) { el('circle', { cx: x, cy: y, r: 10, fill: '#111' }); }
function endDot(x, y) {
  el('circle', { cx: x, cy: y, r: 12, fill: '#fff', stroke: '#111', 'stroke-width': 2 });
  el('circle', { cx: x, cy: y, r: 7, fill: '#111' });
}
function diamond(x, y, r = 20) {
  el('path', { d: `M${x},${y - r} L${x + r + 6},${y} L${x},${y + r} L${x - r - 6},${y} Z`, fill: '#fff', stroke: '#222', 'stroke-width': 1.5 });
  return { x, y, l: x - r - 6, r: x + r + 6, t: y - r, b: y + r };
}
function forkBar(x, y, w) {
  el('rect', { x, y, width: w, height: 6, rx: 2, fill: '#111' });
  return { x, y, w, cx: x + w / 2, b: y + 6 };
}
