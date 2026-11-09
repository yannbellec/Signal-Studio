import dagre from '@dagrejs/dagre';

export const LANE_COLOR = {
  signal: '#4589ff',       // Carbon blue 50
  setting: '#a56eff',      // Carbon purple 50
  construction: '#08bdba', // Carbon teal 40
};

export const NODE_W = 214;
const HEAD_H = 58;
const ROW_H = 22;
const FOOT_H = 46;

const isSignalPort = (p) => p.startsWith('channels_') || p.startsWith('signal_');

/** Inputs and outputs of each gear, read from the wires (the app declares ports per wire). */
export function portsOf(card) {
  const ports = {};
  for (const i of card.instances) ports[i.id] = { inputs: [], outputs: [] };
  for (const w of card.wires) {
    const a = ports[w.from], b = ports[w.to];
    if (a && !a.outputs.includes(w.fromPort)) a.outputs.push(w.fromPort);
    if (b && !b.inputs.includes(w.toPort)) b.inputs.push(w.toPort);
  }
  return ports;
}

export function nodeHeight(p) {
  return HEAD_H + Math.max(p.inputs.length, p.outputs.length, 1) * ROW_H + 8 + FOOT_H;
}

/** Signal line first, then settings and constructions next to the gear they feed. */
export function layoutCard(card) {
  const g = new dagre.graphlib.Graph({ multigraph: true });
  g.setGraph({ rankdir: 'LR', nodesep: 22, ranksep: 54, edgesep: 14, marginx: 0, marginy: 0 });
  g.setDefaultEdgeLabel(() => ({}));
  const ports = portsOf(card);
  for (const i of card.instances) g.setNode(i.id, { width: NODE_W, height: nodeHeight(ports[i.id]) });
  card.wires.forEach((w, k) => {
    const sig = isSignalPort(w.fromPort) && isSignalPort(w.toPort);
    g.setEdge(w.from, w.to, { weight: sig ? 8 : 1, minlen: 1 }, 'e' + k);
  });
  dagre.layout(g);
  const pos = {};
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const i of card.instances) {
    const n = g.node(i.id);
    const x = n.x - n.width / 2, y = n.y - n.height / 2;
    pos[i.id] = { x, y, w: n.width, h: n.height };
    minX = Math.min(minX, x); minY = Math.min(minY, y);
    maxX = Math.max(maxX, x + n.width); maxY = Math.max(maxY, y + n.height);
  }
  for (const k in pos) { pos[k].x -= minX; pos[k].y -= minY; }
  return { pos, ports, width: maxX - minX, height: maxY - minY };
}

export function humanize(id) {
  const s = id.replace(/_/g, ' ').replace(/\b(hp|lp)\b/gi, (m) => m.toUpperCase())
    .replace(/\b(n1|n2|ica|psd|fft|cv|tf|tfz|soz|roc|db|cwt|rms|ez|lmm|svm|ltv|ccep|ccsr|car)\b/gi, (m) => m.toUpperCase());
  return s.charAt(0).toUpperCase() + s.slice(1);
}

export const shortGear = (g) => g.replace('signalstudio.gear.', '');

export function signalLine(card) {
  const next = {}, hasIn = new Set();
  for (const w of card.wires) {
    if (!isSignalPort(w.fromPort) || !isSignalPort(w.toPort)) continue;
    if (!(w.from in next)) next[w.from] = w.to;
    hasIn.add(w.to);
  }
  const starts = Object.keys(next).filter((k) => !hasIn.has(k));
  const start = starts.find((k) => k === 'in' || k.endsWith('_in')) || starts[0];
  const line = [];
  for (let c = start; c && !line.includes(c); c = next[c]) line.push(c);
  return line;
}

export { isSignalPort };
