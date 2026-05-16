(function () {
  'use strict';

  const STATE = {
    presets: [
      'Mu/Beta Decoder · 4-class',
      'P300 Speller · binary',
      'SSVEP · 4-target',
      'Error Potential · binary',
      'Sleep Stage · 5-class',
      'Custom · scratch'
    ],
    presetIdx: 0,
    classes: [
      { name: 'Left Hand', color: '#ff5234', prob: 0.62 },
      { name: 'Right Hand', color: '#4ad9ff', prob: 0.18 },
      { name: 'Feet', color: '#f2b339', prob: 0.14 },
      { name: 'Tongue', color: '#a87cff', prob: 0.06 }
    ],
    epoch: 142,
    step: 2840,
    channels: 64,
    windowS: 2.0,
    rms: 12.4,
    snr: 18.2
  };

  const RAIL_SECTIONS = [
    {
      id: 'signal',
      title: 'Signal Input',
      rows: [
        { type: 'select', label: 'channels', options: ['8', '14', '32', '64', '128'], value: 3 },
        { type: 'select', label: 'sample rate', options: ['128', '256', '512', '1000'], value: 1 },
        { type: 'range', label: 'window T', min: 128, max: 1024, step: 32, value: 512, fmt: v => Math.round(v * 2000 / 512) + ' ms' },
        { type: 'select', label: 'reference', options: ['CAR', 'mastoids', 'REST', 'none'], value: 0 },
        { type: 'range', label: 'bandpass lo', min: 0, max: 20, step: 0.1, value: 1, fmt: v => (v / 10).toFixed(1) + ' Hz' },
        { type: 'range', label: 'bandpass hi', min: 20, max: 100, step: 1, value: 50, fmt: v => v + ' Hz' },
        { type: 'toggle', label: 'notch 50Hz', on: true },
        { type: 'toggle', label: 'ICA clean', on: false },
        { type: 'range', label: 'bad ch threshold', min: 50, max: 300, step: 1, value: 100, fmt: v => v + ' µV' },
        { type: 'range', label: 'baseline', min: -500, max: 0, step: 10, value: -200, fmt: v => v + ' ms' }
      ]
    },
    {
      id: 'arch',
      title: 'Architecture',
      rows: [
        { type: 'range', label: 'F₁ filters', min: 4, max: 32, step: 1, value: 16, fmt: v => String(v) },
        { type: 'range', label: 'depth D', min: 1, max: 4, step: 1, value: 2, fmt: v => '×' + v },
        { type: 'range', label: 'F₂ pointwise', min: 8, max: 64, step: 1, value: 32, fmt: v => String(v) },
        { type: 'range', label: 'kernel τ', min: 16, max: 256, step: 1, value: 64, fmt: v => v + ' spl' },
        { type: 'range', label: 'pool 1', min: 2, max: 8, step: 1, value: 4, fmt: v => String(v) },
        { type: 'range', label: 'pool 2', min: 4, max: 16, step: 1, value: 8, fmt: v => String(v) },
        { type: 'range', label: 'dropout', min: 0, max: 100, step: 1, value: 50, fmt: v => (v / 100).toFixed(2) },
        { type: 'select', label: 'dropout type', options: ['standard', 'spatial'], value: 1 },
        { type: 'select', label: 'activation', options: ['ELU', 'ReLU', 'GELU'], value: 0 },
        { type: 'select', label: 'norm', options: ['BatchNorm', 'LayerNorm', 'GroupNorm'], value: 0 },
        { type: 'range', label: 'max-norm', min: 0, max: 40, step: 1, value: 10, fmt: v => (v / 10).toFixed(2) },
        { type: 'select', label: 'classes', options: ['2', '3', '4', '8'], value: 2 }
      ]
    },
    {
      id: 'train',
      title: 'Training',
      rows: [
        { type: 'select', label: 'loss', options: ['cross entropy', 'focal', 'label-smooth'], value: 0 },
        { type: 'range', label: 'learning rate', min: 0, max: 100, step: 1, value: 42, fmt: v => Math.pow(10, -2 - (v / 100) * 3).toExponential(1).replace('e+', 'e') },
        { type: 'range', label: 'weight decay', min: 0, max: 100, step: 1, value: 28, fmt: v => Math.pow(10, -3 - (v / 100) * 3).toExponential(1).replace('e+', 'e') },
        { type: 'range', label: 'batch size', min: 8, max: 256, step: 8, value: 64, fmt: v => String(v) },
        { type: 'range', label: 'epochs', min: 50, max: 500, step: 10, value: 200, fmt: v => String(v) },
        { type: 'range', label: 'patience', min: 5, max: 50, step: 1, value: 20, fmt: v => String(v) },
        { type: 'select', label: 'scheduler', options: ['cosine', 'step', 'plateau'], value: 0 },
        { type: 'toggle', label: 'class balance', on: true }
      ]
    },
    {
      id: 'aug',
      title: 'Augmentation',
      rows: [
        { type: 'range', label: 'time shift', min: 0, max: 200, step: 1, value: 50, fmt: v => '±' + v + ' ms' },
        { type: 'range', label: 'noise SNR', min: 0, max: 40, step: 1, value: 20, fmt: v => v + ' dB' },
        { type: 'range', label: 'ch dropout', min: 0, max: 50, step: 1, value: 10, fmt: v => (v / 100).toFixed(2) },
        { type: 'range', label: 'freq mask', min: 0, max: 15, step: 1, value: 5, fmt: v => v + ' Hz' },
        { type: 'range', label: 'time mask', min: 0, max: 300, step: 1, value: 100, fmt: v => v + ' ms' },
        { type: 'range', label: 'mixup α', min: 0, max: 100, step: 1, value: 40, fmt: v => (v / 100).toFixed(2) },
        { type: 'toggle', label: 'sign flip', on: false },
        { type: 'toggle', label: 'SMOTE', on: false }
      ]
    },
    {
      id: 'inf',
      title: 'Inference',
      rows: [
        { type: 'range', label: 'temperature', min: 50, max: 200, step: 1, value: 120, fmt: v => (v / 100).toFixed(2) },
        { type: 'range', label: 'threshold', min: 0, max: 100, step: 1, value: 50, fmt: v => (v / 100).toFixed(2) },
        { type: 'range', label: 'smoothing', min: 0, max: 1000, step: 10, value: 250, fmt: v => v + ' ms' },
        { type: 'range', label: 'conf. floor', min: 0, max: 100, step: 1, value: 60, fmt: v => (v / 100).toFixed(2) },
        { type: 'select', label: 'output mode', options: ['softmax', 'argmax', 'top-k'], value: 0 }
      ]
    }
  ];

  function renderRail() {
    const mount = document.getElementById('railLeftMount');
    if (!mount) return;
    mount.innerHTML = RAIL_SECTIONS.map(sec => {
      const body = sec.rows.map((row, i) => {
        const pvId = 'pv_' + sec.id + '_' + i;
        if (row.type === 'select') {
          const opts = row.options.map((o, j) => '<option value="' + j + '"' + (j === row.value ? ' selected' : '') + '>' + o + '</option>').join('');
          return '<div class="param-row"><span class="pl">' + row.label + '</span><select class="param-select">' + opts + '</select><span class="pv" style="display:none">—</span></div>';
        }
        if (row.type === 'toggle') {
          return '<div class="param-row"><span class="pl">' + row.label + '</span><div class="param-toggle"><div class="tog' + (row.on ? ' on' : '') + '"></div></div><span class="pv" style="display:none">—</span></div>';
        }
        const v = row.value;
        const fmt0 = row.fmt ? row.fmt(v) : String(v);
        return '<div class="param-row"><span class="pl">' + row.label + '</span>' +
          '<input type="range" class="slider" min="' + row.min + '" max="' + row.max + '" step="' + (row.step || 1) + '" value="' + v + '">' +
          '<span class="pv" id="' + pvId + '">' + fmt0 + '</span></div>';
      }).join('');
      return '<div class="section" data-sec="' + sec.id + '"><div class="section-header"><span class="sh-title">' + sec.title + '</span><span class="sh-chevron">▾</span></div><div class="section-body">' + body + '</div></div>';
    }).join('');

    mount.querySelectorAll('.section-header').forEach(h => {
      h.addEventListener('click', () => h.parentElement.classList.toggle('collapsed'));
    });
    mount.querySelectorAll('.tog').forEach(t => {
      t.addEventListener('click', () => t.classList.toggle('on'));
    });
    mount.querySelectorAll('.param-row').forEach(rowEl => {
      const slider = rowEl.querySelector('input[type=range]');
      const pv = rowEl.querySelector('.pv');
      const label = rowEl.querySelector('.pl');
      if (!slider || !pv || !label) return;
      const lab = label.textContent.trim();
      const row = RAIL_SECTIONS.flatMap(s => s.rows).find(r => r.label === lab);
      slider.addEventListener('input', () => {
        const v = +slider.value;
        if (lab === 'learning rate') { pv.textContent = Math.pow(10, -2 - (v / 100) * 3).toExponential(1).replace('e+', 'e'); return; }
        if (lab === 'weight decay') { pv.textContent = Math.pow(10, -3 - (v / 100) * 3).toExponential(1).replace('e+', 'e'); return; }
        if (row && typeof row.fmt === 'function') pv.textContent = row.fmt(v);
        else pv.textContent = String(v);
      });
    });
  }

  const TABS = [
    { id: 'freq', label: '⌇ Freq Response' },
    { id: 'topo', label: '◉ Topographies' },
    { id: 'flow', label: '⇢ Signal Flow' },
    { id: 'latent', label: '⋮⋮ Latent Space' },
    { id: 'confusion', label: '▦ Confusion' },
    { id: 'curves', label: '∿ Training' },
    { id: 'head', label: '◯ 3D Head' }
  ];

  function renderTabs() {
    const bar = document.getElementById('tabBar');
    if (!bar) return;
    bar.innerHTML = TABS.map((t, i) =>
      '<button type="button" class="tab' + (i === 0 ? ' active' : '') + '" data-panel="' + t.id + '">' + t.label + '</button>'
    ).join('');
    bar.querySelectorAll('.tab').forEach(tab => {
      tab.addEventListener('click', () => {
        const target = tab.dataset.panel;
        bar.querySelectorAll('.tab').forEach(x => x.classList.remove('active'));
        document.querySelectorAll('.panel').forEach(p => p.classList.remove('active'));
        tab.classList.add('active');
        const p = document.querySelector('.panel[data-panel="' + target + '"]');
        if (p) p.classList.add('active');
      });
    });
  }

  function renderClassList() {
    const list = document.getElementById('classList');
    if (!list) return;
    list.innerHTML = STATE.classes.map((c, i) =>
      '<div class="class-row" data-class="' + i + '">' +
      '<span class="class-dot" style="background:' + c.color + '"></span>' +
      '<div><div class="class-name">' + c.name + '</div><div class="class-bar-wrap"><div class="class-bar" style="width:' + (c.prob * 100).toFixed(0) + '%;background:' + c.color + '"></div></div></div>' +
      '<span class="class-prob">' + c.prob.toFixed(2) + '</span></div>'
    ).join('');
  }

  function updateClassBars() {
    const rows = document.querySelectorAll('#classList .class-row');
    STATE.classes.forEach((c, i) => {
      const row = rows[i];
      if (!row) return;
      const bar = row.querySelector('.class-bar');
      const pr = row.querySelector('.class-prob');
      if (bar) bar.style.width = (c.prob * 100).toFixed(1) + '%';
      if (pr) pr.textContent = c.prob.toFixed(2);
    });
  }

  const KNOB_SPECS = [
    { key: 'lr', val: 42, label: 'LEARN RATE', fmt: v => Math.pow(10, -2 - (v / 100) * 3).toExponential(1).replace('e+', 'e') },
    { key: 'drop', val: 50, label: 'DROPOUT', fmt: v => (v / 100).toFixed(2) },
    { key: 'batch', val: 60, label: 'BATCH SIZE', fmt: v => String(Math.round(8 + (v / 100) * 248)) },
    { key: 'mixup', val: 40, label: 'MIXUP α', fmt: v => (v / 100).toFixed(2) },
    { key: 'temp', val: 60, label: 'TEMPERATURE', fmt: v => (0.5 + (v / 100) * 1.5).toFixed(2) }
  ];

  function renderKnobRack() {
    const rack = document.getElementById('ndKnobRack');
    if (!rack) return;
    rack.innerHTML = KNOB_SPECS.map(k => {
      const dash = (k.val / 100) * 188;
      return '<div class="ndknob" data-knob="' + k.key + '" data-val="' + k.val + '">' +
        '<div class="ndknob-wrap">' +
        '<svg class="knob-arc" viewBox="0 0 88 88" aria-hidden="true">' +
        '<circle cx="44" cy="44" r="40" fill="none" stroke="#26262b" stroke-width="2.5" stroke-dasharray="188 360" stroke-linecap="round" transform="rotate(135 44 44)"/>' +
        '<circle class="arc-fill" cx="44" cy="44" r="40" fill="none" stroke="var(--accent)" stroke-width="2.5" stroke-dasharray="' + dash + ' 360" stroke-linecap="round" transform="rotate(135 44 44)"/>' +
        '</svg><div class="ndknob-body"><div class="ndknob-indicator"></div></div></div>' +
        '<div class="ndknob-label">' + k.label + '</div><div class="ndknob-value">' + k.fmt(k.val) + '</div></div>';
    }).join('');

    rack.querySelectorAll('.ndknob').forEach(knobEl => {
      const body = knobEl.querySelector('.ndknob-body');
      const ind = knobEl.querySelector('.ndknob-indicator');
      const fill = knobEl.querySelector('.arc-fill');
      const valEl = knobEl.querySelector('.ndknob-value');
      const spec = KNOB_SPECS.find(s => s.key === knobEl.dataset.knob);
      let val = +knobEl.dataset.val;
      function render() {
        const angle = -135 + (val / 100) * 270;
        if (ind) ind.style.transform = 'translateX(-1px) rotate(' + angle + 'deg)';
        if (fill) fill.setAttribute('stroke-dasharray', (val / 100) * 188 + ' 360');
        if (valEl && spec) valEl.textContent = spec.fmt(val);
        knobEl.dataset.val = String(val);
      }
      render();
      let active = false, startY = 0, startVal = 0;
      body.addEventListener('mousedown', e => { active = true; startY = e.clientY; startVal = val; e.preventDefault(); });
      document.addEventListener('mousemove', e => {
        if (!active) return;
        val = Math.max(0, Math.min(100, startVal + (startY - e.clientY) * 0.6));
        render();
      });
      document.addEventListener('mouseup', () => { active = false; });
    });
  }

  const presetNameEl = document.getElementById('presetName');
  const presetPrev = document.getElementById('presetPrev');
  const presetNext = document.getElementById('presetNext');
  if (presetNameEl) presetNameEl.textContent = STATE.presets[STATE.presetIdx];
  if (presetPrev) presetPrev.addEventListener('click', () => {
    STATE.presetIdx = (STATE.presetIdx - 1 + STATE.presets.length) % STATE.presets.length;
    if (presetNameEl) presetNameEl.textContent = STATE.presets[STATE.presetIdx];
  });
  if (presetNext) presetNext.addEventListener('click', () => {
    STATE.presetIdx = (STATE.presetIdx + 1) % STATE.presets.length;
    if (presetNameEl) presetNameEl.textContent = STATE.presets[STATE.presetIdx];
  });

  document.querySelectorAll('.top-tools .tool-btn').forEach(btn => {
    btn.addEventListener('click', () => {
      if (btn.id === 'learnBtn') {
        btn.classList.toggle('active');
        const led = document.getElementById('ledStatus');
        if (led) led.classList.toggle('idle', !btn.classList.contains('active'));
        return;
      }
      if (btn.dataset.toggle === 'ab') btn.classList.toggle('active');
    });
  });

  document.querySelectorAll('.opt-btn').forEach(b => {
    b.addEventListener('click', () => {
      const parent = b.parentElement;
      if (!parent || !parent.classList.contains('bb-section')) return;
      parent.querySelectorAll('.opt-btn').forEach(x => x.classList.remove('on'));
      b.classList.add('on');
    });
  });
  document.querySelectorAll('.pill').forEach(p => {
    p.addEventListener('click', () => p.classList.toggle('off'));
  });
  const recBtn = document.querySelector('.transport-btn.rec');
  if (recBtn) recBtn.addEventListener('click', function () { this.classList.toggle('on'); });

  const eegCanvas = document.getElementById('eegCanvas');
  const eegCtx = eegCanvas && eegCanvas.getContext('2d');
  const NCH = 16;
  const HISTORY = 800;
  const eegHistory = Array.from({ length: NCH }, () => new Float32Array(HISTORY));
  const eegPhase = Array.from({ length: NCH }, (_, i) => Math.random() * 6.28);
  let eegFrame = 0;

  function generateSample(ch, t) {
    const alpha = Math.sin(t * 0.21 + eegPhase[ch]) * (0.6 + Math.sin(t * 0.013) * 0.4);
    const beta = Math.sin(t * 0.45 + eegPhase[ch] * 1.7) * 0.25;
    const noise = (Math.random() - 0.5) * 0.4;
    const blink = (ch < 3 && Math.random() < 0.001) ? Math.random() * 3 : 0;
    const mu = (ch >= 4 && ch <= 9) ? Math.sin(t * 0.31) * 0.5 * Math.exp(-Math.pow((eegFrame % 200 - 100) / 50, 2)) : 0;
    return alpha + beta + noise + blink + mu;
  }

  function drawEEG() {
    if (!eegCtx) return;
    const w = eegCanvas.width;
    const h = eegCanvas.height;
    eegCtx.clearRect(0, 0, w, h);
    for (let c = 0; c < NCH; c++) {
      for (let i = 0; i < HISTORY - 1; i++) eegHistory[c][i] = eegHistory[c][i + 1];
      eegHistory[c][HISTORY - 1] = generateSample(c, eegFrame);
    }
    eegFrame++;
    for (let c = 0; c < NCH; c++) {
      const yBase = (c + 0.5) * h / NCH;
      const last = Math.abs(eegHistory[c][HISTORY - 1]);
      if (last > 1.2) {
        const grad = eegCtx.createRadialGradient(w - 30, yBase, 0, w - 30, yBase, 60);
        grad.addColorStop(0, 'rgba(255,82,52,' + Math.min(0.35, last * 0.15) + ')');
        grad.addColorStop(1, 'rgba(255,82,52,0)');
        eegCtx.fillStyle = grad;
        eegCtx.fillRect(w - 100, yBase - 40, 100, 80);
      }
    }
    for (let c = 0; c < NCH; c++) {
      const yBase = (c + 0.5) * h / NCH;
      const amp = h / NCH * 0.4;
      eegCtx.beginPath();
      eegCtx.lineWidth = 0.9;
      const intensity = Math.abs(eegHistory[c][HISTORY - 1]);
      const opacity = Math.min(1, 0.45 + intensity * 0.35);
      eegCtx.strokeStyle = c >= 4 && c <= 9
        ? 'rgba(255,' + Math.floor(120 + intensity * 50) + ',' + Math.floor(70 + intensity * 20) + ',' + opacity + ')'
        : 'rgba(220,220,225,' + (opacity * 0.7) + ')';
      for (let i = 0; i < HISTORY; i++) {
        const x = (i / HISTORY) * w;
        const y = yBase - eegHistory[c][i] * amp;
        if (i === 0) eegCtx.moveTo(x, y);
        else eegCtx.lineTo(x, y);
      }
      eegCtx.stroke();
      eegCtx.fillStyle = 'rgba(160,160,170,0.5)';
      eegCtx.font = '9px ' + getComputedStyle(document.documentElement).getPropertyValue('--font-mono').trim() || 'monospace';
      eegCtx.fillText('Ch' + String(c + 1).padStart(2, '0'), 4, yBase + 3);
    }
    eegCtx.strokeStyle = 'rgba(255,82,52,0.9)';
    eegCtx.lineWidth = 1;
    eegCtx.setLineDash([4, 3]);
    eegCtx.beginPath();
    eegCtx.moveTo(w - 1, 0);
    eegCtx.lineTo(w - 1, h);
    eegCtx.stroke();
    eegCtx.setLineDash([]);
  }

  function buildFreqSvg() {
    const freqSvg = document.getElementById('freqSvg');
    if (!freqSvg) return;
    const W = 800, H = 280;
    const colors = Array.from({ length: 16 }, (_, i) => {
      const t = i / 15;
      return 'hsl(' + (15 + t * 35) + ', ' + (75 + t * 15) + '%, ' + (55 - t * 10) + '%)';
    });
    const peakFreqs = [3, 5, 7, 9, 10, 11, 12, 14, 17, 20, 22, 25, 28, 32, 38, 45];
    let svg = '<defs><linearGradient id="freqFill" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="rgba(255,82,52,0.25)"/><stop offset="1" stop-color="rgba(255,82,52,0)"/></linearGradient></defs>';
    for (let i = 1; i < 5; i++) {
      svg += '<line x1="0" y1="' + ((H / 5) * i) + '" x2="' + W + '" y2="' + ((H / 5) * i) + '" stroke="rgba(255,255,255,0.04)" stroke-width="0.5"/>';
    }
    [{ f: 4, x: 80 }, { f: 8, x: 160 }, { f: 13, x: 260 }, { f: 30, x: 540 }].forEach(b => {
      svg += '<line x1="' + b.x + '" y1="0" x2="' + b.x + '" y2="' + H + '" stroke="rgba(255,255,255,0.06)" stroke-width="0.5" stroke-dasharray="2 3"/>';
      svg += '<text x="' + (b.x + 4) + '" y="' + (H - 6) + '" font-family="var(--font-mono)" font-size="9" fill="#6a6a72">' + b.f + ' Hz</text>';
    });
    for (let k = 0; k < 16; k++) {
      let path = '';
      let fillPath = '';
      const peak = peakFreqs[k];
      for (let x = 0; x <= W; x += 4) {
        const f = 0.5 * Math.exp((x / W) * Math.log(100));
        const sigma = 2.5 + Math.sin(k) * 1.2;
        const mag = Math.exp(-Math.pow((f - peak) / sigma, 2)) * (0.6 + Math.sin(k * 1.7) * 0.25);
        const rolloff = 1 / (1 + Math.pow(f / 60, 4));
        const dbVal = mag * rolloff;
        const y = H - 30 - dbVal * (H - 50);
        path += (x === 0 ? 'M' : 'L') + x + ' ' + y.toFixed(1) + ' ';
        if (x === 0) fillPath = 'M ' + x + ' ' + (H - 30) + ' L ' + x + ' ' + y.toFixed(1) + ' ';
        else fillPath += 'L ' + x + ' ' + y.toFixed(1) + ' ';
      }
      fillPath += 'L ' + W + ' ' + (H - 30) + ' Z';
      svg += '<path d="' + fillPath + '" fill="' + colors[k] + '" opacity="0.06"/>';
      svg += '<path d="' + path.trim() + '" fill="none" stroke="' + colors[k] + '" stroke-width="1.2" opacity="0.75"/>';
    }
    [{ name: 'δ', x: 30, c: '#5a5a60' }, { name: 'θ', x: 100, c: '#5a5a60' }, { name: 'α', x: 220, c: 'var(--accent)' }, { name: 'β', x: 400, c: 'var(--accent)' }, { name: 'γ', x: 660, c: '#5a5a60' }].forEach(b => {
      svg += '<text x="' + b.x + '" y="18" font-family="var(--font-mono)" font-size="11" font-weight="600" fill="' + b.c + '">' + b.name + '</text>';
    });
    svg += '<text x="6" y="14" font-family="var(--font-mono)" font-size="9" fill="#6a6a72">|H(f)|</text>';
    freqSvg.innerHTML = svg;
  }

  function buildTopo() {
    const grid = document.getElementById('topoGrid');
    if (!grid) return;
    const presets = [
      { cx: 35, cy: 50, sigma: 12, name: 'C3' }, { cx: 65, cy: 50, sigma: 12, name: 'C4' },
      { cx: 50, cy: 30, sigma: 14, name: 'Fz' }, { cx: 50, cy: 75, sigma: 16, name: 'Oz' },
      { cx: 25, cy: 35, sigma: 10, name: 'F3' }, { cx: 75, cy: 35, sigma: 10, name: 'F4' }, { cx: 50, cy: 50, sigma: 20, name: 'Cz' }
    ];
    let html = '';
    for (let i = 0; i < 32; i++) {
      const focus = presets[i % presets.length];
      const flip = i % 2 === 0 ? 1 : -1;
      const drift = (Math.random() - 0.5) * 10;
      const cx = focus.cx + drift;
      const cy = focus.cy + drift;
      let svg = '<svg viewBox="0 0 100 100">';
      for (let r = 30; r > 0; r -= 3) {
        const mag = Math.exp(-Math.pow(r / focus.sigma, 2));
        const opacity = mag * 0.7;
        const color = flip > 0
          ? 'rgba(255, ' + Math.floor(82 + mag * 100) + ', ' + Math.floor(52 + mag * 30) + ', ' + opacity + ')'
          : 'rgba(' + Math.floor(74 + mag * 40) + ', ' + Math.floor(217 - mag * 60) + ', 255, ' + opacity + ')';
        svg += '<circle cx="' + cx + '" cy="' + cy + '" r="' + r + '" fill="' + color + '"/>';
      }
      svg += '<circle cx="50" cy="50" r="32" fill="none" stroke="rgba(220,220,225,0.4)" stroke-width="1"/>';
      svg += '<path d="M 47 19 L 50 14 L 53 19" fill="none" stroke="rgba(220,220,225,0.4)" stroke-width="1"/>';
      svg += '<ellipse cx="18" cy="50" rx="3" ry="6" fill="none" stroke="rgba(220,220,225,0.3)" stroke-width="0.8"/>';
      svg += '<ellipse cx="82" cy="50" rx="3" ry="6" fill="none" stroke="rgba(220,220,225,0.3)" stroke-width="0.8"/>';
      svg += '</svg>';
      html += '<div class="topo-cell"><div>' + svg + '</div><div class="tc-label">F' + String(i + 1).padStart(2, '0') + ' · ' + focus.name + '</div></div>';
    }
    grid.innerHTML = html;
  }

  function buildFlow() {
    const svg = document.getElementById('flowSvg');
    if (!svg) return;
    const stages = [
      { x: 30, w: 80, label: 'INPUT', dims: '(1, 64, 512)', color: '#3a3a40', desc: 'raw EEG' },
      { x: 160, w: 110, label: 'TEMPORAL CONV', dims: '(F₁, 64, 512)', color: 'var(--accent)', desc: '1×τ kernels · F₁=16' },
      { x: 320, w: 110, label: 'DEPTHWISE', dims: '(F₁·D, 1, 128)', color: 'var(--accent)', desc: 'C×1 · spatial · pool/4' },
      { x: 480, w: 110, label: 'SEPARABLE', dims: '(F₂, 1, 16)', color: 'var(--accent)', desc: '1×16 · pool/8' },
      { x: 640, w: 100, label: 'GAP + FC', dims: '(F₂)', color: '#4ad9ff', desc: 'global avg · dense' },
      { x: 780, w: 90, label: 'OUTPUT', dims: '(4)', color: '#4ad9ff', desc: 'softmax · classes' }
    ];
    let html = '<defs><marker id="arrow" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M 0 0 L 10 5 L 0 10 z" fill="rgba(255,82,52,0.6)"/></marker></defs>';
    for (let i = 0; i < stages.length - 1; i++) {
      const x1 = stages[i].x + stages[i].w;
      const x2 = stages[i + 1].x;
      html += '<line x1="' + x1 + '" y1="140" x2="' + (x2 - 4) + '" y2="140" stroke="rgba(255,82,52,0.5)" stroke-width="1.5" marker-end="url(#arrow)"/>';
      html += '<circle cx="' + x1 + '" cy="140" r="3" fill="var(--accent)"><animate attributeName="cx" from="' + x1 + '" to="' + (x2 - 4) + '" dur="2.2s" begin="' + (i * 0.4) + 's" repeatCount="indefinite"/><animate attributeName="opacity" values="0;1;1;0" dur="2.2s" begin="' + (i * 0.4) + 's" repeatCount="indefinite"/></circle>';
    }
    stages.forEach(s => {
      html += '<rect x="' + s.x + '" y="110" width="' + s.w + '" height="62" rx="6" fill="rgba(20,12,12,0.85)" stroke="' + s.color + '" stroke-width="1"/>';
      html += '<text x="' + (s.x + s.w / 2) + '" y="132" text-anchor="middle" font-size="10" font-weight="700" fill="' + s.color + '" letter-spacing="1">' + s.label + '</text>';
      html += '<text x="' + (s.x + s.w / 2) + '" y="148" text-anchor="middle" font-family="var(--font-mono)" font-size="9" fill="#f3f3f5">' + s.dims + '</text>';
      html += '<text x="' + (s.x + s.w / 2) + '" y="162" text-anchor="middle" font-size="9" fill="#a4a4ac" font-style="italic">' + s.desc + '</text>';
    });
    html += '<text x="450" y="60" text-anchor="middle" font-size="11" font-weight="600" fill="#a4a4ac" letter-spacing="2">EEGNet · Compact CNN · 2.4K params</text>';
    html += '<text x="450" y="80" text-anchor="middle" font-family="var(--font-mono)" font-size="9" fill="#6a6a72">Lawhern et al. (2018)</text>';
    html += '<text x="450" y="220" text-anchor="middle" font-size="9" fill="#6a6a72" letter-spacing="1">RECEPTIVE FIELD · 250 ms · 64 channels</text>';
    svg.innerHTML = html;
  }

  function buildLatent() {
    const svg = document.getElementById('latentSvg');
    if (!svg) return;
    const clusters = [
      { cx: 220, cy: 90, color: '#ff5234', label: 'L hand', n: 100, r: 50 },
      { cx: 560, cy: 100, color: '#4ad9ff', label: 'R hand', n: 100, r: 55 },
      { cx: 230, cy: 200, color: '#f2b339', label: 'Feet', n: 100, r: 45 },
      { cx: 580, cy: 210, color: '#a87cff', label: 'Tongue', n: 100, r: 50 }
    ];
    let html = '';
    for (let i = 0; i < 8; i++) {
      html += '<line x1="' + (i * 100) + '" y1="0" x2="' + (i * 100) + '" y2="280" stroke="rgba(255,255,255,0.03)" stroke-width="0.5"/>';
      html += '<line x1="0" y1="' + (i * 40) + '" x2="800" y2="' + (i * 40) + '" stroke="rgba(255,255,255,0.03)" stroke-width="0.5"/>';
    }
    clusters.forEach(c => {
      for (let i = 0; i < c.n; i++) {
        const angle = Math.random() * 6.28;
        const r = Math.random() * c.r;
        const x = c.cx + Math.cos(angle) * r + (Math.random() - 0.5) * 10;
        const y = c.cy + Math.sin(angle) * r + (Math.random() - 0.5) * 10;
        html += '<circle cx="' + x.toFixed(1) + '" cy="' + y.toFixed(1) + '" r="2" fill="' + c.color + '" opacity="' + (0.35 + Math.random() * 0.45).toFixed(2) + '"/>';
      }
      html += '<text x="' + c.cx + '" y="' + (c.cy - c.r - 8) + '" text-anchor="middle" font-size="10" fill="' + c.color + '" font-weight="500">' + c.label + '</text>';
    });
    html += '<circle cx="240" cy="80" r="6" fill="none" stroke="#fff" stroke-width="1.5"><animate attributeName="r" values="5;9;5" dur="1.2s" repeatCount="indefinite"/><animate attributeName="opacity" values="1;0.3;1" dur="1.2s" repeatCount="indefinite"/></circle>';
    html += '<circle cx="240" cy="80" r="3" fill="#fff"/><text x="252" y="82" font-size="9" fill="#fff">live</text>';
    html += '<text x="780" y="270" text-anchor="end" font-size="9" fill="#5c5c61">UMAP·1</text><text x="10" y="20" font-size="9" fill="#5c5c61">UMAP·2</text>';
    svg.innerHTML = html;
  }

  function buildConfusion() {
    const grid = document.getElementById('confusionGrid');
    if (!grid) return;
    const labels = ['L', 'R', 'F', 'T'];
    const M = [[105, 8, 4, 3], [9, 102, 3, 6], [5, 4, 108, 3], [3, 6, 4, 107]];
    grid.style.gridTemplateColumns = '28px repeat(4, 52px)';
    let html = '<div></div>';
    labels.forEach(l => {
      html += '<div style="display:flex;align-items:center;justify-content:center;font-size:10px;color:var(--text-2);height:20px">' + l + '</div>';
    });
    for (let i = 0; i < 4; i++) {
      html += '<div style="display:flex;align-items:center;justify-content:center;font-size:10px;color:var(--text-2);width:28px">' + labels[i] + '</div>';
      for (let j = 0; j < 4; j++) {
        const v = M[i][j];
        const isDiag = i === j;
        const intensity = v / 120;
        const bg = isDiag
          ? 'rgba(255, ' + Math.floor(82 + intensity * 80) + ', ' + Math.floor(52 + intensity * 40) + ', ' + (0.25 + intensity * 0.65) + ')'
          : 'rgba(74, 217, 255, ' + (0.05 + intensity * 0.4) + ')';
        const color = isDiag ? '#fff' : (intensity > 0.05 ? '#cfd5da' : '#5c5c61');
        html += '<div class="confusion-cell" style="background:' + bg + ';color:' + color + '">' + v + '</div>';
      }
    }
    grid.innerHTML = html;
  }

  function buildCurves() {
    const svg = document.getElementById('curvesSvg');
    if (!svg) return;
    const W = 800, H = 280, pad = 36;
    let html = '';
    for (let i = 1; i < 5; i++) {
      html += '<line x1="' + pad + '" y1="' + (pad + i * (H - pad * 2) / 5) + '" x2="' + (W - pad) + '" y2="' + (pad + i * (H - pad * 2) / 5) + '" stroke="rgba(255,255,255,0.04)" stroke-width="0.5"/>';
    }
    const N = 142;
    let trainPath = '', valPath = '';
    for (let e = 0; e < N; e++) {
      const x = pad + (e / 199) * (W - pad * 2);
      const trainLoss = 1.4 * Math.exp(-e / 30) + 0.18 + Math.sin(e * 0.3) * 0.015;
      const valLoss = 1.4 * Math.exp(-e / 35) + 0.28 + Math.sin(e * 0.21 + 1) * 0.035 + (e > 100 ? 0.04 : 0);
      const ty = pad + (1 - trainLoss / 1.6) * (H - pad * 2);
      const vy = pad + (1 - valLoss / 1.6) * (H - pad * 2);
      trainPath += (e === 0 ? 'M' : 'L') + x + ' ' + ty.toFixed(1) + ' ';
      valPath += (e === 0 ? 'M' : 'L') + x + ' ' + vy.toFixed(1) + ' ';
    }
    html += '<path d="' + valPath + '" fill="none" stroke="#4ad9ff" stroke-width="1.5" opacity="0.85"/>';
    html += '<path d="' + trainPath + '" fill="none" stroke="#ff5234" stroke-width="1.5"/>';
    const cx = pad + (141 / 199) * (W - pad * 2);
    html += '<line x1="' + cx + '" y1="' + pad + '" x2="' + cx + '" y2="' + (H - pad) + '" stroke="rgba(255,255,255,0.4)" stroke-width="0.5" stroke-dasharray="3 3"/>';
    for (let e = 0; e <= 200; e += 50) {
      const x = pad + (e / 199) * (W - pad * 2);
      html += '<text x="' + x + '" y="' + (H - 10) + '" text-anchor="middle" font-size="9" fill="#5c5c61">' + e + '</text>';
    }
    html += '<text x="' + (W / 2) + '" y="' + (H - 22) + '" text-anchor="middle" font-size="9" fill="#6a6a72">epoch</text>';
    svg.innerHTML = html;
  }

  function buildHead() {
    const svg = document.getElementById('headSvg');
    if (!svg) return;
    const electrodes = [
      { name: 'Fz', x: 180, y: 80, w: 0.4 }, { name: 'F3', x: 130, y: 90, w: 0.5 }, { name: 'F4', x: 230, y: 90, w: 0.5 },
      { name: 'C3', x: 115, y: 150, w: 0.95 }, { name: 'Cz', x: 180, y: 150, w: 0.55 }, { name: 'C4', x: 245, y: 150, w: 0.92 },
      { name: 'P3', x: 130, y: 200, w: 0.4 }, { name: 'Pz', x: 180, y: 200, w: 0.35 }, { name: 'P4', x: 230, y: 200, w: 0.4 },
      { name: 'O1', x: 150, y: 240, w: 0.3 }, { name: 'Oz', x: 180, y: 240, w: 0.25 }, { name: 'O2', x: 210, y: 240, w: 0.3 }
    ];
    let html = '<defs><radialGradient id="ringGlow"><stop offset="0" stop-color="rgba(255,82,52,0.6)"/><stop offset="1" stop-color="rgba(255,82,52,0)"/></radialGradient></defs>';
    html += '<ellipse cx="180" cy="160" rx="120" ry="130" fill="rgba(20,12,12,0.6)" stroke="rgba(220,220,225,0.25)" stroke-width="1"/>';
    html += '<path d="M 170 35 L 180 18 L 190 35" fill="none" stroke="rgba(220,220,225,0.4)" stroke-width="1.2"/>';
    html += '<ellipse cx="58" cy="160" rx="8" ry="22" fill="none" stroke="rgba(220,220,225,0.35)" stroke-width="1"/>';
    html += '<ellipse cx="302" cy="160" rx="8" ry="22" fill="none" stroke="rgba(220,220,225,0.35)" stroke-width="1"/>';
    electrodes.forEach(e => {
      const glowR = 8 + e.w * 18;
      html += '<circle cx="' + e.x + '" cy="' + e.y + '" r="' + glowR + '" fill="url(#ringGlow)" opacity="' + e.w + '"/>';
      html += '<circle cx="' + e.x + '" cy="' + e.y + '" r="5" fill="rgba(15,8,8,0.95)" stroke="' + (e.w > 0.7 ? '#ff5234' : 'rgba(220,220,225,0.5)') + '" stroke-width="' + (e.w > 0.7 ? 1.5 : 0.8) + '"/>';
      if (e.w > 0.7) html += '<circle cx="' + e.x + '" cy="' + e.y + '" r="2" fill="#ff5234"/>';
      html += '<text x="' + e.x + '" y="' + (e.y - 9) + '" text-anchor="middle" font-size="9" font-weight="' + (e.w > 0.7 ? 600 : 400) + '" fill="' + (e.w > 0.7 ? '#ff5234' : '#a4a4ac') + '">' + e.name + '</text>';
    });
    svg.innerHTML = html;
  }

  const saliencyCanvas = document.getElementById('saliencyCanvas');
  const sCtx = saliencyCanvas && saliencyCanvas.getContext('2d');
  function drawSaliency() {
    if (!sCtx) return;
    const w = saliencyCanvas.width, h = saliencyCanvas.height;
    sCtx.fillStyle = '#0d0606';
    sCtx.fillRect(0, 0, w, h);
    const cells = 32, rows = 8;
    const cw = w / cells, ch = h / rows;
    for (let r = 0; r < rows; r++) {
      for (let c = 0; c < cells; c++) {
        const noise = Math.random();
        const peak = Math.exp(-Math.pow((c - 25 + Math.sin(Date.now() * 0.001 + r) * 2) / 4, 2));
        const mag = peak * (0.5 + noise * 0.5) * (r > 2 && r < 6 ? 1 : 0.3);
        sCtx.fillStyle = 'rgba(255, ' + Math.floor(82 + mag * 80) + ', ' + Math.floor(52 + mag * 50) + ', ' + (mag * 0.85) + ')';
        sCtx.fillRect(c * cw, r * ch, cw + 0.5, ch + 0.5);
      }
    }
  }

  const gaugeArc = document.getElementById('gaugeArc');
  const gaugeNum = document.getElementById('gaugeNum');
  const ndMeterIn = document.getElementById('ndMeterIn');
  const ndMeterOut = document.getElementById('ndMeterOut');
  const ndMeterTk = document.getElementById('ndMeterTk');
  let masterRot = 0;

  function updateLive() {
    let total = 0;
    STATE.classes.forEach(c => {
      c.prob = Math.max(0.01, c.prob + (Math.random() - 0.5) * 0.06);
      total += c.prob;
    });
    STATE.classes.forEach((c, i) => {
      c.prob /= total;
    });
    updateClassBars();
    const conf = Math.max.apply(null, STATE.classes.map(c => c.prob));
    if (gaugeArc) gaugeArc.setAttribute('stroke-dasharray', (conf * 100).toFixed(0) + ' 100');
    if (gaugeNum) gaugeNum.textContent = Math.round(conf * 100);
    if (ndMeterIn) ndMeterIn.style.width = (55 + Math.sin(Date.now() * 0.002) * 15 + Math.random() * 8).toFixed(0) + '%';
    if (ndMeterOut) ndMeterOut.style.width = (40 + Math.sin(Date.now() * 0.003) * 12 + Math.random() * 6).toFixed(0) + '%';
    STATE.rms = 12.4 + Math.sin(Date.now() * 0.001) * 1.5;
    STATE.snr = 18.2 + Math.sin(Date.now() * 0.0007) * 1.2;
    const rmsEl = document.getElementById('rmsStat');
    const snrEl = document.getElementById('snrStat');
    if (rmsEl) rmsEl.textContent = STATE.rms.toFixed(1) + ' µV';
    if (snrEl) snrEl.textContent = STATE.snr.toFixed(1) + ' dB';
    const tl = document.getElementById('trainLoss');
    const vl = document.getElementById('valLoss');
    const va = document.getElementById('valAcc');
    if (tl) tl.textContent = (0.421 + (Math.random() - 0.5) * 0.012).toFixed(3);
    if (vl) vl.textContent = (0.487 + (Math.random() - 0.5) * 0.018).toFixed(3);
    if (va) va.textContent = (87.3 + (Math.random() - 0.5) * 0.6).toFixed(1) + '%';
    const vk = document.getElementById('valKappa');
    if (vk) vk.textContent = (0.83 + (Math.random() - 0.5) * 0.02).toFixed(2);
    const itrEl = document.getElementById('itr');
    if (itrEl) itrEl.textContent = (38.4 + (Math.random() - 0.5) * 1.2).toFixed(1);
    const pc = document.getElementById('paramCount');
    if (pc) pc.textContent = (2.4 + (Math.random() - 0.5) * 0.04).toFixed(1) + 'K';
    const lu = document.getElementById('lastUpdate');
    if (lu) lu.textContent = 'live · ' + Math.max(8, Math.round(12 + Math.random() * 14)) + 'ms';
    const now = new Date();
    const ct = document.getElementById('clockTime');
    if (ct) ct.textContent = now.toTimeString().slice(0, 8);
    STATE.step++;
    const cs = document.getElementById('clockStep');
    if (cs) cs.textContent = STATE.step.toLocaleString();
  }

  let ndDrag = null;
  const masterEl = document.getElementById('ndMeterMaster');
  if (masterEl && ndMeterTk) {
    masterEl.addEventListener('mousedown', e => {
      e.preventDefault();
      ndDrag = { y0: e.clientY, r0: masterRot };
    });
    document.addEventListener('mousemove', e => {
      if (!ndDrag) return;
      masterRot = ndDrag.r0 + (ndDrag.y0 - e.clientY) * 2;
      ndMeterTk.style.transform = 'rotate(' + masterRot + 'deg)';
    });
    document.addEventListener('mouseup', () => { ndDrag = null; });
  }

  function fitCanvas() {
    if (!eegCanvas || !eegCanvas.parentElement) return;
    const rect = eegCanvas.parentElement.getBoundingClientRect();
    eegCanvas.width = Math.max(320, rect.width * 2);
    eegCanvas.height = Math.max(200, rect.height * 2);
  }

  function loop() {
    drawEEG();
    drawSaliency();
    requestAnimationFrame(loop);
  }

  renderRail();
  renderTabs();
  renderClassList();
  renderKnobRack();
  buildFreqSvg();
  buildTopo();
  buildFlow();
  buildLatent();
  buildConfusion();
  buildCurves();
  buildHead();
  fitCanvas();
  window.addEventListener('resize', fitCanvas);
  loop();
  setInterval(updateLive, 100);
})();
