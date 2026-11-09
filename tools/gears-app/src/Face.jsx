import { memo } from 'react';
import { LANE_COLOR } from './layout.js';

/* One hue per family, all from the Carbon palette. */
export const FAMILY_HUE = {
  'Filters': ['#0f62fe', '#4589ff'],
  'Reference and channels': ['#007d79', '#08bdba'],
  'Epochs and cleaning': ['#8a3ffc', '#a56eff'],
  'Spectral and time-frequency': ['#1192e8', '#33b1ff'],
  'CCEP': ['#d02670', '#ff7eb6'],
  'Connectivity': ['#198038', '#42be65'],
  'Statistics and models': ['#b28600', '#f1c21b'],
};

function seeded(str) {
  let h = 2166136261;
  for (let i = 0; i < str.length; i++) { h ^= str.charCodeAt(i); h = Math.imul(h, 16777619); }
  return () => { h ^= h << 13; h ^= h >>> 17; h ^= h << 5; return ((h >>> 0) % 10000) / 10000; };
}

/** The front of a folder: blurred colour field, the card's own montage drawn small, its name. */
export const Face = memo(function Face({ card, layout, index, total }) {
  const [deep, light] = FAMILY_HUE[card.family] || ['#0f62fe', '#4589ff'];
  const r = seeded(card.key);
  const blobs = [0, 1, 2].map(() => ({ x: 10 + r() * 80, y: 10 + r() * 80, s: 38 + r() * 40 }));
  const bg = [
    `radial-gradient(circle at ${blobs[0].x}% ${blobs[0].y}%, ${light}66 0, transparent ${blobs[0].s}%)`,
    `radial-gradient(circle at ${blobs[1].x}% ${blobs[1].y}%, ${deep}88 0, transparent ${blobs[1].s}%)`,
    `radial-gradient(circle at ${blobs[2].x}% ${blobs[2].y}%, #ffffff14 0, transparent ${blobs[2].s}%)`,
    'linear-gradient(160deg, #1c1c1c, #0b0b0b)',
  ].join(',');
  const { pos, width, height } = layout;
  const pad = 40;
  const vb = `${-pad} ${-pad} ${width + pad * 2} ${height + pad * 2}`;
  const lanes = { signal: 0, setting: 0, construction: 0 };
  card.instances.forEach((i) => { lanes[i.lane] = (lanes[i.lane] || 0) + 1; });
  return (
    <div className="gf" style={{ background: bg }}>
      <div className="gf-grain" />
      <svg className="gf-map" viewBox={vb} preserveAspectRatio="xMidYMid meet" aria-hidden="true">
        {card.wires.map((w, k) => {
          const a = pos[w.from], b = pos[w.to];
          if (!a || !b) return null;
          const x1 = a.x + a.w, y1 = a.y + a.h / 2, x2 = b.x, y2 = b.y + b.h / 2;
          const c = Math.max(40, Math.abs(x2 - x1) / 2);
          const lane = card.instances.find((i) => i.id === w.from)?.lane;
          return <path key={k} d={`M${x1},${y1} C${x1 + c},${y1} ${x2 - c},${y2} ${x2},${y2}`}
            stroke={LANE_COLOR[lane] || '#fff'} strokeWidth={lane === 'signal' ? 5 : 3} fill="none" opacity=".55" />;
        })}
        {card.instances.map((i) => {
          const p = pos[i.id];
          return <g key={i.id}>
            <rect x={p.x} y={p.y} width={p.w} height={p.h} fill="#161616" fillOpacity=".78" stroke="#ffffff30" strokeWidth="2" />
            <rect x={p.x} y={p.y} width={p.w} height="8" fill={LANE_COLOR[i.lane]} />
            <rect x={p.x + 18} y={p.y + 28} width={p.w * 0.55} height="10" fill="#ffffff55" />
            <rect x={p.x + 18} y={p.y + 46} width={p.w * 0.35} height="7" fill="#ffffff26" />
          </g>;
        })}
      </svg>
      <div className="gf-top">
        <span>{String(index + 1).padStart(2, '0')} / {String(total).padStart(2, '0')}</span>
        <span>{card.family}</span>
      </div>
      <div className="gf-bottom">
        <div className="gf-name">{card.name}</div>
        <div className="gf-meta">
          <span>{card.instances.length} gears</span>
          <span>{card.wires.length} wires</span>
          <span className="gf-lanes">
            {Object.entries(lanes).filter(([, n]) => n).map(([l, n]) =>
              <i key={l} style={{ '--c': LANE_COLOR[l] }}>{n} {l}</i>)}
          </span>
        </div>
      </div>
      <div className="gf-sheen" />
    </div>
  );
});
