import { createRoot } from 'react-dom/client';
import { useCallback, useEffect, useLayoutEffect, useMemo, useRef, useState } from 'react';
import { animate } from 'motion';
import { Face } from './Face.jsx';
import { Panel } from './Panel.jsx';
import { layoutCard } from './layout.js';
import '@xyflow/react/dist/style.css';
import './gears.css';

const STEP = 120; // px of page scroll per folder
const clamp = (v, a, b) => Math.min(b, Math.max(a, v));
const lerp = (a, b, t) => a + (b - a) * t;
const reduced = typeof matchMedia !== 'undefined' && matchMedia('(prefers-reduced-motion: reduce)').matches;

function useSize(ref) {
  const [s, setS] = useState({ w: 1200, h: 800 });
  useLayoutEffect(() => {
    const ro = new ResizeObserver(([e]) => setS({ w: e.contentRect.width, h: e.contentRect.height }));
    ro.observe(ref.current);
    return () => ro.disconnect();
  }, [ref]);
  return s;
}

function Stage({ data }) {
  const [family, setFamily] = useState('All');
  const cards = useMemo(() => data.cards.filter((c) => family === 'All' || c.family === family), [data, family]);
  const layouts = useMemo(() => Object.fromEntries(data.cards.map((c) => [c.key, layoutCard(c)])), [data]);
  const track = useRef(null), stage = useRef(null), planes = useRef([]);
  const size = useSize(stage);
  const st = useRef({ pos: 0, target: 0, hover: -1, open: 0, sel: -1, ox: 0.5, oy: 0.5 });
  const [active, setActive] = useState(0);
  const [openIdx, setOpenIdx] = useState(-1);
  const [panelOn, setPanelOn] = useState(false);
  const n = cards.length;
  const narrow = size.w < 760;

  // Panel = flat folder. The folder is drawn at panel size and scaled down in the stack.
  const m = narrow ? 0 : 24;
  const W = Math.min(size.w - m * 2, 1480), H = size.h - m * 2;
  const s0 = clamp((narrow ? size.w * 0.62 : Math.min(600, size.w * 0.4)) / W, 0.12, 0.7);

  const pose = useCallback((i) => {
    const S = st.current, d = i - S.pos;
    const mag = Math.exp(-(d * d) / 0.7);
    const hv = S.hover === i ? 1 : 0;
    const bx = narrow ? -size.w * 0.02 : -size.w * 0.13, by = narrow ? -size.h * 0.05 : size.h * 0.06;
    const sx = narrow ? size.w * 0.06 : size.w * 0.046, sy = size.h * 0.05, sz = 120;
    let x, y, z, op;
    if (d >= 0) {
      x = bx + d * sx; y = by - d * sy; z = -d * sz; op = d > 14 ? 0 : 1 - clamp((d - 9) / 5, 0, 1);
    } else {
      x = bx + d * sx * 3.2; y = by - d * sy * 0.4; z = -d * 40; op = clamp(1 + d * 1.4, 0, 1);
    }
    z += mag * 190 + hv * 70; y -= mag * size.h * 0.05 + hv * 14;
    const ry = -40 + mag * 18 + hv * 6, rx = 7 - mag * 3;
    return { x, y, z, ry, rx, s: s0 * (1 + hv * 0.03), op, d };
  }, [size, s0, narrow]);

  const paint = useCallback(() => {
    const S = st.current;
    const t = reduced ? (S.open > 0.5 ? 1 : 0) : S.open;
    for (let i = 0; i < n; i++) {
      const el = planes.current[i];
      if (!el) continue;
      let p = pose(i);
      if (i === S.sel) {
        const k = t;
        p = { x: lerp(p.x, 0, k), y: lerp(p.y, 0, k), z: lerp(p.z, 0, k), ry: lerp(p.ry, 0, k), rx: lerp(p.rx, 0, k), s: lerp(p.s, 1, k), op: Math.max(p.op, k), d: p.d };
      } else if (S.sel >= 0) {
        p.op *= 1 - t; p.z -= t * 600; p.x += (p.d >= 0 ? 1 : -1) * t * size.w * 0.2;
      }
      el.style.transform = `translate(-50%,-50%) translate3d(${p.x}px,${p.y}px,${p.z}px) rotateY(${p.ry}deg) rotateX(${p.rx}deg) scale(${p.s})`;
      el.style.opacity = p.op;
      el.style.visibility = p.op < 0.01 ? 'hidden' : 'visible';
      el.style.zIndex = i === S.sel ? 5000 : String(2000 - Math.round(p.d * 20));
      el.style.setProperty('--glare', String(Math.exp(-(p.d * p.d) / 0.5)));
    }
    if (stage.current) stage.current.style.perspectiveOrigin = `${30 + S.ox * 40}% ${30 + S.oy * 40}%`;
  }, [n, pose, size]);

  // Page scroll drives the stack; a spring smooths it.
  useEffect(() => {
    let raf = 0, last = performance.now();
    const read = () => {
      const r = track.current.getBoundingClientRect();
      const span = r.height - stage.current.offsetHeight;
      st.current.target = span > 0 ? clamp(-r.top / span, 0, 1) * (n - 1) : 0;
    };
    const loop = (now) => {
      const dt = Math.min(0.05, (now - last) / 1000); last = now;
      const S = st.current;
      if (S.sel < 0) read();
      const k = reduced ? 1 : 1 - Math.exp(-dt * 9);
      S.pos += (S.target - S.pos) * k;
      paint();
      const a = clamp(Math.round(S.pos), 0, n - 1);
      setActive((v) => (v === a ? v : a));
      raf = requestAnimationFrame(loop);
    };
    raf = requestAnimationFrame(loop);
    return () => cancelAnimationFrame(raf);
  }, [n, paint]);

  const trackTop = () => track.current.getBoundingClientRect().top + window.scrollY;
  const goTo = useCallback((i) => {
    window.scrollTo({ top: trackTop() + i * STEP + 1, behavior: reduced ? 'auto' : 'smooth' });
  }, []);

  const open = useCallback((i) => {
    const S = st.current;
    if (S.sel >= 0) return;
    S.sel = i; S.target = i; setOpenIdx(i);
    document.documentElement.classList.add('gears-locked');
    animate(S.open, 1, {
      type: 'spring', stiffness: 110, damping: 20, mass: 1,
      onUpdate: (v) => { S.open = v; if (v > 0.9) setPanelOn(true); },
    });
  }, []);

  const close = useCallback(() => {
    const S = st.current;
    setPanelOn(false);
    animate(S.open, 0, {
      type: 'spring', stiffness: 120, damping: 22,
      onUpdate: (v) => { S.open = v; },
      onComplete: () => { S.sel = -1; setOpenIdx(-1); document.documentElement.classList.remove('gears-locked'); },
    });
  }, []);

  const click = (i) => {
    if (Math.abs(i - st.current.pos) < 0.5) open(i); else goTo(i);
  };

  useEffect(() => {
    const k = (e) => {
      if (st.current.sel >= 0) return;
      const r = track.current.getBoundingClientRect();
      if (r.top > 60 || r.bottom < window.innerHeight - 60) return;
      const a = Math.round(st.current.pos);
      if (e.key === 'ArrowDown' || e.key === 'ArrowRight') { e.preventDefault(); goTo(Math.min(n - 1, a + 1)); }
      if (e.key === 'ArrowUp' || e.key === 'ArrowLeft') { e.preventDefault(); goTo(Math.max(0, a - 1)); }
      if (e.key === 'Enter' && document.activeElement?.closest('.gs-stage')) { e.preventDefault(); open(a); }
    };
    window.addEventListener('keydown', k);
    return () => window.removeEventListener('keydown', k);
  }, [n, goTo, open]);

  // Deep link: /gears/#band_pass opens that card.
  useEffect(() => {
    const key = decodeURIComponent(location.hash.slice(1));
    const i = cards.findIndex((c) => c.key === key);
    if (i >= 0) { track.current.scrollIntoView(); setTimeout(() => { goTo(i); setTimeout(() => open(i), 900); }, 50); }
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  const setFam = (f) => {
    setFamily(f); st.current.pos = 0; st.current.target = 0;
    window.scrollTo({ top: trackTop() + 1, behavior: 'auto' });
  };

  const cur = cards[active];
  const sel = openIdx >= 0 ? cards[openIdx] : null;

  return (
    <div className="gs-track" ref={track} style={{ height: `calc(100svh - var(--gs-top) + ${(n - 1) * STEP}px)` }}>
      <div className={'gs-stage' + (openIdx >= 0 ? ' is-open' : '')} ref={stage} tabIndex={-1}
        onPointerMove={(e) => { const r = e.currentTarget.getBoundingClientRect(); st.current.ox = (e.clientX - r.left) / r.width; st.current.oy = (e.clientY - r.top) / r.height; }}>
        <div className="gs-scene">
          {cards.map((c, i) => (
            <button key={c.key} ref={(el) => (planes.current[i] = el)} className="gs-plane"
              style={{ width: W, height: H }}
              aria-label={`${c.name}, ${c.instances.length} gears. Open.`}
              onPointerEnter={() => (st.current.hover = i)} onPointerLeave={() => (st.current.hover = -1)}
              onClick={() => click(i)} tabIndex={i === active ? 0 : -1}>
              <Face card={c} layout={layouts[c.key]} index={i} total={n} />
            </button>
          ))}
        </div>

        <div className={'gs-ui' + (openIdx >= 0 ? ' is-hidden' : '')}>
          <div className="gs-fams" role="toolbar" aria-label="Filter by family">
            {['All', ...data.families].map((f) => (
              <button key={f} className={f === family ? 'on' : ''} onClick={() => setFam(f)}>{f}</button>
            ))}
          </div>
          <ol className="gs-rail" aria-label="Cards">
            {cards.map((c, i) => (
              <li key={c.key} className={i === active ? 'on' : ''}><button onClick={() => goTo(i)}>{c.name}</button></li>
            ))}
          </ol>
          {cur && (
            <div className="gs-now">
              <div className="gs-idx"><b>{String(active + 1).padStart(2, '0')}</b><span>/ {String(n).padStart(2, '0')}</span></div>
              <div className="gs-cap">
                <span className="gs-fam">{cur.family}</span>
                <span className="gs-name">{cur.name}</span>
              </div>
              <button className="gs-open" onClick={() => (Math.abs(active - st.current.pos) < 0.5 ? open(active) : goTo(active))}>
                Open the gears
                <svg viewBox="0 0 16 16" width="16" height="16" aria-hidden="true"><path d="M9 3.3 8.3 4l3.5 3.5H2v1h9.8L8.3 12l.7.7L13.7 8z" fill="currentColor" /></svg>
              </button>
            </div>
          )}
          <div className="gs-hint">Scroll to browse &middot; click a folder to open it</div>
          <div className="gs-progress"><i style={{ transform: `scaleX(${n > 1 ? active / (n - 1) : 1})` }} /></div>
        </div>

        {sel && (
          <div className={'gs-panel' + (panelOn ? ' on' : '')} style={{ width: W, height: H }}>
            {panelOn && <Panel card={sel} gears={data.gears} layout={layouts[sel.key]} onClose={close} />}
          </div>
        )}
      </div>
    </div>
  );
}

const root = document.getElementById('gears-stack');
if (root) {
  fetch(root.dataset.src || '/assets/data/gears.json')
    .then((r) => r.json())
    .then((data) => {
      const c = document.querySelector('[data-gears-count]');
      if (c) c.textContent = data.cards.length;
      createRoot(root).render(<Stage data={data} />);
    })
    .catch(() => { root.innerHTML = '<p class="gs-err">The gears could not be loaded. Reload the page to try again.</p>'; });
}
