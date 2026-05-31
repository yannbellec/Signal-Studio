/* global Chart */
(function (global) {
  'use strict';

  const CLASS_COLORS = [
    { line: '#5eb0ff', fill: 'rgba(94, 176, 255, 0.25)' },
    { line: '#ff6b6b', fill: 'rgba(255, 107, 107, 0.22)' },
    { line: '#3eb489', fill: 'rgba(62, 180, 137, 0.22)' },
    { line: '#e6a23c', fill: 'rgba(230, 162, 60, 0.22)' },
    { line: '#b794f6', fill: 'rgba(183, 148, 246, 0.22)' },
    { line: '#48dbfb', fill: 'rgba(72, 219, 251, 0.22)' },
    { line: '#f39c12', fill: 'rgba(243, 156, 18, 0.22)' },
    { line: '#95a5a6', fill: 'rgba(149, 165, 166, 0.22)' }
  ];

  const PLOT_BG = '#1a1c20';
  const GRID = 'rgba(255,255,255,0.07)';
  const AXIS = 'rgba(255,255,255,0.18)';
  const TICK = '#a8adb8';
  const TITLE = '#e0e4ec';

  let charts = {};

  function panePrefix(canvas) {
    return (canvas && canvas.id) ? canvas.id : 'pane';
  }

  function ckey(canvas, type) {
    return panePrefix(canvas) + '::' + type;
  }

  function destroyChart(id) {
    if (charts[id]) {
      charts[id].destroy();
      delete charts[id];
    }
  }

  function destroyPaneCharts(canvas) {
    const prefix = panePrefix(canvas) + '::';
    Object.keys(charts).forEach(k => {
      if (k.indexOf(prefix) === 0) destroyChart(k);
    });
  }

  function destroyAllCharts() {
    Object.keys(charts).forEach(destroyChart);
  }

  function layoutCanvas(canvas) {
    const box = canvas.parentElement;
    if (!box) return null;
    const w = Math.max(10, box.clientWidth);
    const h = Math.max(10, box.clientHeight);
    const dpr = Math.max(1, window.devicePixelRatio || 1);
    canvas.width = Math.floor(w * dpr);
    canvas.height = Math.floor(h * dpr);
    canvas.style.width = w + 'px';
    canvas.style.height = h + 'px';
    const ctx = canvas.getContext('2d');
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    return { ctx, w, h };
  }

  function plotMetrics(canvas) {
    let w = 320;
    let h = 260;
    if (canvas && canvas.parentElement) {
      w = Math.max(10, canvas.parentElement.clientWidth);
      h = Math.max(10, canvas.parentElement.clientHeight);
    } else if (canvas && canvas.w != null && canvas.h != null) {
      w = canvas.w;
      h = canvas.h;
    }
    const side = Math.min(w, h);
    const tick = Math.max(12, Math.min(17, Math.round(side / 19)));
    const title = Math.max(13, Math.min(19, Math.round(side / 17)));
    const legend = Math.max(11, Math.min(14, Math.round(side / 23)));
    const cell = Math.max(12, Math.min(17, Math.round(side / 24)));
    const lineW = Math.max(2, Math.min(3.5, side / 90));
    return {
      w, h, side, tick, title, legend, cell, lineW,
      padL: Math.max(50, Math.round(w * 0.13)),
      padR: Math.max(14, Math.round(w * 0.04)),
      padT: Math.max(22, Math.round(h * 0.05)),
      padB: Math.max(38, Math.round(h * 0.1))
    };
  }

  function deepMerge(target, src) {
    if (!src) return target;
    Object.keys(src).forEach(k => {
      const sv = src[k];
      if (sv && typeof sv === 'object' && !Array.isArray(sv) && !(sv instanceof Array)) {
        if (!target[k] || typeof target[k] !== 'object') target[k] = {};
        deepMerge(target[k], sv);
      } else {
        target[k] = sv;
      }
    });
    return target;
  }

  function chartOptions(canvas, extra) {
    const m = plotMetrics(canvas);
    const base = {
      responsive: true,
      maintainAspectRatio: false,
      animation: false,
      layout: { padding: { top: 2, right: 6, bottom: 2, left: 2 } },
      plugins: {
        legend: {
          display: true,
          position: 'top',
          align: 'center',
          fullSize: false,
          labels: {
            color: '#d4d8e0',
            font: { size: m.legend, weight: 'bold' },
            boxWidth: Math.round(m.legend + 4),
            padding: 6
          }
        },
        tooltip: {
          enabled: true,
          titleFont: { size: m.tick },
          bodyFont: { size: m.tick }
        }
      },
      scales: {
        x: {
          ticks: { color: TICK, font: { size: m.tick }, maxTicksLimit: 6 },
          grid: { color: GRID },
          border: { color: AXIS, width: 1.5 }
        },
        y: {
          ticks: { color: TICK, font: { size: m.tick }, maxTicksLimit: 6 },
          grid: { color: GRID },
          border: { color: AXIS, width: 1.5 }
        }
      }
    };
    return deepMerge(base, extra || {});
  }

  function scheduleChartResize(chart) {
    if (!chart) return;
    const run = () => {
      try {
        chart.resize();
        chart.update('none');
      } catch (e) { /* ignore */ }
    };
    window.setTimeout(run, 0);
    window.setTimeout(run, 80);
  }

  function classLetter(classLabels, idx) {
    const id = (classLabels && classLabels[idx] !== undefined) ? classLabels[idx] : idx;
    return classIdLabel(id);
  }

  function classIdLabel(classId) {
    if (classId === 0) return 'A';
    if (classId === 1) return 'B';
    if (classId == null) return '?';
    return String(classId + 1);
  }

  function drawNoData(ctx, w, h, msg) {
    const fs = Math.max(13, Math.round(Math.min(w, h) / 18));
    ctx.fillStyle = PLOT_BG;
    ctx.fillRect(0, 0, w, h);
    ctx.fillStyle = TICK;
    ctx.font = fs + 'px system-ui, sans-serif';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(msg || 'No data - Train first', w / 2, h / 2);
  }

  function drawPlotTitle(ctx, m, title, subtitle) {
    ctx.fillStyle = TITLE;
    ctx.font = '600 ' + m.title + 'px system-ui, sans-serif';
    ctx.textAlign = 'left';
    ctx.fillText(title, 10, m.title + 6);
    if (subtitle) {
      ctx.fillStyle = TICK;
      ctx.font = m.tick + 'px system-ui, sans-serif';
      ctx.fillText(subtitle, 10, m.title + m.tick + 10);
    }
  }

  function drawLinearAxes(ctx, plot, xMin, xMax, yMin, yMax, xLabel, yLabel, nTicks, tickPx) {
    const nt = nTicks || 5;
    const fs = tickPx || 12;
    ctx.strokeStyle = AXIS;
    ctx.lineWidth = 1.25;
    ctx.strokeRect(plot.x, plot.y, plot.w, plot.h);
    ctx.fillStyle = TICK;
    ctx.font = fs + 'px system-ui, sans-serif';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'top';
    for (let i = 0; i <= nt; i++) {
      const t = i / nt;
      const xv = xMin + t * (xMax - xMin);
      const px = plot.x + t * plot.w;
      ctx.strokeStyle = GRID;
      ctx.beginPath();
      ctx.moveTo(px, plot.y);
      ctx.lineTo(px, plot.y + plot.h);
      ctx.stroke();
      ctx.fillStyle = TICK;
      ctx.fillText(xv.toFixed(2), px, plot.y + plot.h + 4);
    }
    ctx.textAlign = 'right';
    ctx.textBaseline = 'middle';
    for (let i = 0; i <= nt; i++) {
      const t = i / nt;
      const yv = yMax - t * (yMax - yMin);
      const py = plot.y + t * plot.h;
      ctx.strokeStyle = GRID;
      ctx.beginPath();
      ctx.moveTo(plot.x, py);
      ctx.lineTo(plot.x + plot.w, py);
      ctx.stroke();
      ctx.fillStyle = TICK;
      ctx.fillText(yv.toFixed(2), plot.x - 4, py);
    }
    if (xLabel) {
      ctx.textAlign = 'center';
      ctx.textBaseline = 'top';
      ctx.fillStyle = '#aaa';
      ctx.font = (fs + 1) + 'px system-ui, sans-serif';
      ctx.fillText(xLabel, plot.x + plot.w / 2, plot.y + plot.h + fs + 6);
    }
    if (yLabel) {
      ctx.save();
      ctx.translate(plot.x - fs - 14, plot.y + plot.h / 2);
      ctx.rotate(-Math.PI / 2);
      ctx.textAlign = 'center';
      ctx.fillStyle = '#aaa';
      ctx.font = (fs + 1) + 'px system-ui, sans-serif';
      ctx.fillText(yLabel, 0, 0);
      ctx.restore();
    }
  }

  function gaussianPDF(x, mean, std) {
    const s = Math.max(std, 1e-9);
    return (1 / (s * Math.sqrt(2 * Math.PI))) * Math.exp(-0.5 * Math.pow((x - mean) / s, 2));
  }

  function renderGaussian(canvas, payload, showEmpirical) {
    if (typeof Chart === 'undefined') return;
    if (!payload || !payload.ok || !payload.features || !payload.features.length) {
      const layout = layoutCanvas(canvas);
      if (layout) drawNoData(layout.ctx, layout.w, layout.h, payload && payload.error ? payload.error : 'No distribution data');
      return;
    }
    const feat = payload.features[payload._featureIndex || 0];
    const model = feat.model || [];
    const empirical = showEmpirical ? (feat.empirical || []) : [];
    let minX = Infinity, maxX = -Infinity;
    [...model, ...empirical].forEach(c => {
      if (!c) return;
      minX = Math.min(minX, c.mean - 4 * c.std);
      maxX = Math.max(maxX, c.mean + 4 * c.std);
    });
    if (!isFinite(minX)) { minX = -1; maxX = 1; }
    const m = plotMetrics(canvas);
    const nSteps = 160;
    const step = (maxX - minX) / nSteps;
    const datasets = [];
    let yMax = 1e-12;
    model.forEach((mc, k) => {
      const col = CLASS_COLORS[k % CLASS_COLORS.length];
      const pts = [];
      for (let i = 0; i <= nSteps; i++) {
        const x = minX + i * step;
        const y = gaussianPDF(x, mc.mean, mc.std);
        if (y > yMax) yMax = y;
        pts.push({ x, y });
      }
      datasets.push({
        label: `Class ${classIdLabel(mc.class_id != null ? mc.class_id : k)} model`,
        data: pts,
        borderColor: col.line,
        backgroundColor: col.fill,
        fill: true,
        borderWidth: m.lineW + 0.5,
        pointRadius: 0,
        tension: 0.25,
        parsing: false
      });
    });
    empirical.forEach((ec, k) => {
      const col = CLASS_COLORS[k % CLASS_COLORS.length];
      const pts = [];
      for (let i = 0; i <= nSteps; i++) {
        const x = minX + i * step;
        const y = gaussianPDF(x, ec.mean, ec.std);
        if (y > yMax) yMax = y;
        pts.push({ x, y });
      }
      datasets.push({
        label: `Class ${classIdLabel(ec.class_id != null ? ec.class_id : k)} emp.`,
        data: pts,
        borderColor: col.line,
        borderDash: [6, 4],
        fill: false,
        borderWidth: m.lineW,
        pointRadius: 0,
        tension: 0.25,
        parsing: false
      });
    });
    destroyChart(ckey(canvas, 'gaussian'));
    const chart = new Chart(canvas.getContext('2d'), {
      type: 'line',
      data: { datasets },
      options: chartOptions(canvas, {
        plugins: {
          legend: {
            display: true,
            position: 'top',
            align: 'center',
            fullSize: false,
            labels: {
              font: { size: m.legend, weight: 'bold' },
              filter: function (item) {
                return (item.text || '').indexOf('emp.') < 0;
              }
            }
          }
        },
        scales: {
          x: {
            type: 'linear',
            min: minX,
            max: maxX,
            title: {
              display: true,
              text: feat.name || 'Feature',
              color: '#c8ccd4',
              font: { size: m.title, weight: 'bold' },
              padding: { top: 2, bottom: 4 }
            },
            ticks: { maxTicksLimit: 6, font: { size: m.tick } }
          },
          y: {
            min: 0,
            max: yMax * 1.12,
            title: {
              display: true,
              text: 'Density',
              color: '#c8ccd4',
              font: { size: m.title, weight: 'bold' },
              padding: { top: 0, bottom: 6 }
            },
            ticks: { maxTicksLimit: 6, font: { size: m.tick } }
          }
        }
      })
    });
    charts[ckey(canvas, 'gaussian')] = chart;
    scheduleChartResize(chart);
  }

  function renderConfusion(canvas, viz) {
    destroyChart(ckey(canvas, 'confusion'));
    const layout = layoutCanvas(canvas);
    if (!layout) return;
    const { ctx, w, h } = layout;
    ctx.fillStyle = PLOT_BG;
    ctx.fillRect(0, 0, w, h);
    if (!viz || !viz.ok || !viz.matrix_counts) {
      drawNoData(ctx, w, h, viz && viz.error ? viz.error : 'No confusion matrix');
      return;
    }
    const m = plotMetrics(canvas);
    const mat = viz.matrix_counts;
    const n = mat.length;
    const top = m.padT + m.title + (viz.accuracy != null || viz.macro_f1 != null ? m.tick + 8 : 4);
    const plot = { x: m.padL, y: top, w: w - m.padL - m.padR, h: h - top - m.padB };
    const cw = plot.w / n;
    const ch = plot.h / n;
    let maxV = 1;
    mat.forEach(row => row.forEach(v => { maxV = Math.max(maxV, v); }));
    const acc = viz.accuracy != null ? `Acc ${(viz.accuracy * 100).toFixed(1)}%` : '';
    const f1 = viz.macro_f1 != null ? `  F1 ${viz.macro_f1.toFixed(3)}` : '';
    drawPlotTitle(ctx, m, 'Confusion matrix (hold-out)', acc + f1);
    for (let i = 0; i < n; i++) {
      for (let j = 0; j < n; j++) {
        const v = mat[i][j];
        const t = v / maxV;
        const hit = i === j;
        ctx.fillStyle = hit
          ? `rgba(62,180,137,${0.2 + t * 0.7})`
          : `rgba(218,62,62,${0.12 + t * 0.5})`;
        ctx.fillRect(plot.x + j * cw + 1, plot.y + i * ch + 1, cw - 2, ch - 2);
        ctx.fillStyle = '#e8e8e8';
        ctx.font = m.cell + 'px ui-monospace, monospace';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText(String(v), plot.x + j * cw + cw / 2, plot.y + i * ch + ch / 2);
      }
    }
    ctx.fillStyle = TICK;
    ctx.font = m.tick + 'px system-ui, sans-serif';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'bottom';
    for (let j = 0; j < n; j++)
      ctx.fillText(classLetter(viz.class_labels, j), plot.x + j * cw + cw / 2, plot.y - 4);
    ctx.textAlign = 'right';
    ctx.textBaseline = 'middle';
    for (let i = 0; i < n; i++)
      ctx.fillText(classLetter(viz.class_labels, i), plot.x - 8, plot.y + i * ch + ch / 2);
    ctx.textAlign = 'center';
    ctx.fillStyle = '#aaa';
    ctx.font = (m.tick + 1) + 'px system-ui, sans-serif';
    ctx.fillText('Predicted', plot.x + plot.w / 2, plot.y + plot.h + m.tick + 8);
    ctx.save();
    ctx.translate(m.tick + 10, plot.y + plot.h / 2);
    ctx.rotate(-Math.PI / 2);
    ctx.fillText('True', 0, 0);
    ctx.restore();
  }

  function renderCovariance(canvas, viz) {
    destroyChart(ckey(canvas, 'covariance'));
    const layout = layoutCanvas(canvas);
    if (!layout) return;
    const { ctx, w, h } = layout;
    ctx.fillStyle = PLOT_BG;
    ctx.fillRect(0, 0, w, h);
    if (!viz || !viz.ok || !viz.points) {
      drawNoData(ctx, w, h, viz && viz.error ? viz.error : 'No scatter data');
      return;
    }
    const m = plotMetrics(canvas);
    const lim = viz.plot_limits || { x_min: -1, x_max: 1, y_min: -1, y_max: 1 };
    const top = m.padT + m.title + 6;
    const plot = { x: m.padL, y: top, w: w - m.padL - m.padR, h: h - top - m.padB };
    const xMap = x => plot.x + ((x - lim.x_min) / (lim.x_max - lim.x_min)) * plot.w;
    const yMap = y => plot.y + plot.h - ((y - lim.y_min) / (lim.y_max - lim.y_min)) * plot.h;
    drawPlotTitle(ctx, m, 'Covariance 2D', (viz.feature_x || 'X') + ' x ' + (viz.feature_y || 'Y'));
    drawLinearAxes(ctx, plot, lim.x_min, lim.x_max, lim.y_min, lim.y_max,
      viz.feature_x || 'Feature X', viz.feature_y || 'Feature Y', 5, m.tick);
    (viz.boundaries && viz.boundaries.gnb && viz.boundaries.gnb.polylines || []).forEach(pl => {
      if (!pl || pl.length < 2) return;
      ctx.strokeStyle = 'rgba(94, 201, 255, 0.65)';
      ctx.lineWidth = 1.5;
      ctx.beginPath();
      pl.forEach((pt, i) => {
        const px = xMap(pt[0]);
        const py = yMap(pt[1]);
        if (i === 0) ctx.moveTo(px, py);
        else ctx.lineTo(px, py);
      });
      ctx.stroke();
    });
    viz.points.forEach(p => {
      const col = CLASS_COLORS[(p.class_id || 0) % CLASS_COLORS.length];
      const mis = p.predicted != null && p.class_id != null && p.predicted !== p.class_id;
      ctx.fillStyle = col.line;
      ctx.beginPath();
      ctx.arc(xMap(p.x), yMap(p.y), mis ? 5 : 3.5, 0, Math.PI * 2);
      ctx.fill();
      if (mis) {
        ctx.strokeStyle = '#ff6b6b';
        ctx.lineWidth = 1.5;
        ctx.stroke();
      }
    });
    ctx.fillStyle = TICK;
    ctx.font = m.tick + 'px system-ui, sans-serif';
    ctx.textAlign = 'left';
    ctx.fillText('correct / misclassified', plot.x, h - m.tick - 4);
  }

  function renderRoc(canvas, viz) {
    if (typeof Chart === 'undefined') return;
    if (!viz || !viz.ok) {
      const layout = layoutCanvas(canvas);
      if (layout) drawNoData(layout.ctx, layout.w, layout.h, viz && viz.error ? viz.error : 'No ROC data');
      return;
    }
    const datasets = (viz.curves_ovr || []).map((c, i) => {
      const col = CLASS_COLORS[i % CLASS_COLORS.length];
      const auc = c.auc != null ? c.auc.toFixed(3) : '—';
      return {
        label: `Class ${classLetter(viz.class_labels, i)} AUC=${auc}`,
        data: (c.curve || []).map(p => ({ x: p.fpr, y: p.tpr })),
        borderColor: col.line,
        borderWidth: plotMetrics(canvas).lineW,
        pointRadius: 0,
        fill: false,
        parsing: false
      };
    });
    datasets.push({
      label: 'Chance',
      data: [{ x: 0, y: 0 }, { x: 1, y: 1 }],
      borderColor: 'rgba(255,255,255,0.25)',
      borderDash: [4, 4],
      pointRadius: 0,
      parsing: false
    });
    const m = plotMetrics(canvas);
    destroyChart(ckey(canvas, 'roc'));
    const chart = new Chart(canvas.getContext('2d'), {
      type: 'line',
      data: { datasets },
      options: chartOptions(canvas, {
        plugins: {
          legend: {
            labels: { font: { size: m.legend } }
          }
        },
        scales: {
          x: {
            min: 0, max: 1,
            title: {
              display: true,
              text: 'False positive rate',
              color: '#c8ccd4',
              font: { size: m.title, weight: 'bold' }
            },
            ticks: { font: { size: m.tick } }
          },
          y: {
            min: 0, max: 1,
            title: {
              display: true,
              text: 'True positive rate',
              color: '#c8ccd4',
              font: { size: m.title, weight: 'bold' }
            },
            ticks: { font: { size: m.tick } }
          }
        }
      })
    });
    charts[ckey(canvas, 'roc')] = chart;
    scheduleChartResize(chart);
  }

  function renderFeatureBars(canvas, viz) {
    if (typeof Chart === 'undefined') return;
    if (!viz || !viz.ok || !viz.features) {
      const layout = layoutCanvas(canvas);
      if (layout) drawNoData(layout.ctx, layout.w, layout.h, viz && viz.error ? viz.error : 'No feature data');
      return;
    }
    const m = plotMetrics(canvas);
    const feats = viz.features.slice(0, 20);
    destroyChart(ckey(canvas, 'features'));
    const chart = new Chart(canvas.getContext('2d'), {
      type: 'bar',
      data: {
        labels: feats.map(f => {
          const n = f.name || '';
          return n.length > 28 ? n.slice(0, 26) + '…' : n;
        }),
        datasets: [{
          label: 'Variance ratio',
          data: feats.map(f => f.variance_ratio),
          backgroundColor: 'rgba(0, 217, 255, 0.5)',
          borderColor: '#5eb0ff',
          borderWidth: 1
        }]
      },
      options: chartOptions(canvas, {
        indexAxis: 'y',
        plugins: { legend: { display: false } },
        scales: {
          x: {
            title: {
              display: true,
              text: 'Variance ratio (between / within class)',
              color: '#c8ccd4',
              font: { size: m.title, weight: 'bold' }
            },
            beginAtZero: true,
            ticks: { font: { size: m.tick } }
          },
          y: { ticks: { color: TICK, font: { size: m.tick }, autoSkip: false } }
        }
      })
    });
    charts[ckey(canvas, 'features')] = chart;
    scheduleChartResize(chart);
  }

  function renderCalibration(canvas, viz) {
    if (typeof Chart === 'undefined') return;
    if (!viz || !viz.ok) {
      const layout = layoutCanvas(canvas);
      if (layout) drawNoData(layout.ctx, layout.w, layout.h, viz && viz.error ? viz.error : 'No calibration data');
      return;
    }
    const datasets = [];
    (viz.curves_ovr || []).forEach((row, i) => {
      const col = CLASS_COLORS[i % CLASS_COLORS.length];
      const uncal = row.uncalibrated && row.uncalibrated.points;
      if (uncal && uncal.length) {
        datasets.push({
          label: `Class ${classLetter(viz.class_labels, i)}`,
          data: uncal.map(p => ({ x: p.mean_predicted, y: p.fraction_positive })),
          borderColor: col.line,
          backgroundColor: col.fill,
          showLine: true,
          pointRadius: 3,
          parsing: false
        });
      }
    });
    datasets.push({
      label: 'Perfect calibration',
      data: [{ x: 0, y: 0 }, { x: 1, y: 1 }],
      borderColor: 'rgba(255,255,255,0.3)',
      borderDash: [5, 5],
      pointRadius: 0,
      parsing: false
    });
    const m = plotMetrics(canvas);
    destroyChart(ckey(canvas, 'calibration'));
    const chart = new Chart(canvas.getContext('2d'), {
      type: 'scatter',
      data: { datasets },
      options: chartOptions(canvas, {
        scales: {
          x: {
            min: 0, max: 1,
            title: {
              display: true,
              text: 'Mean predicted probability',
              color: '#c8ccd4',
              font: { size: m.title, weight: 'bold' }
            },
            ticks: { font: { size: m.tick } }
          },
          y: {
            min: 0, max: 1,
            title: {
              display: true,
              text: 'Fraction of positives',
              color: '#c8ccd4',
              font: { size: m.title, weight: 'bold' }
            },
            ticks: { font: { size: m.tick } }
          }
        }
      })
    });
    charts[ckey(canvas, 'calibration')] = chart;
    scheduleChartResize(chart);
  }

  function renderLogProba(canvas, viz) {
    destroyChart(ckey(canvas, 'logproba'));
    const layout = layoutCanvas(canvas);
    if (!layout) return;
    const { ctx, w, h } = layout;
    ctx.fillStyle = PLOT_BG;
    ctx.fillRect(0, 0, w, h);
    if (!viz || !viz.ok || !viz.trials) {
      drawNoData(ctx, w, h, viz && viz.error ? viz.error : 'No log-proba trials');
      return;
    }
    const m = plotMetrics(canvas);
    const trials = viz.trials.slice(0, 60);
    const nCls = (viz.class_labels || []).length || 1;
    const top = m.padT + m.title + 6;
    const plot = { x: m.padL, y: top, w: w - m.padL - m.padR, h: h - top - m.padB };
    const cellW = plot.w / nCls;
    const cellH = plot.h / Math.max(trials.length, 1);
    let minL = Infinity, maxL = -Infinity;
    trials.forEach(t => (t.log_proba || []).forEach(v => {
      minL = Math.min(minL, v);
      maxL = Math.max(maxL, v);
    }));
    if (!isFinite(minL)) { minL = 0; maxL = 1; }
    const range = Math.max(maxL - minL, 1e-6);
    drawPlotTitle(ctx, m, 'Log-proba per trial', 'n=' + trials.length + ' epochs');
    ctx.fillStyle = TICK;
    ctx.font = m.tick + 'px system-ui, sans-serif';
    ctx.textAlign = 'center';
    for (let c = 0; c < nCls; c++)
      ctx.fillText(classLetter(viz.class_labels, c), plot.x + c * cellW + cellW / 2, plot.y - 4);
    ctx.textAlign = 'right';
    ctx.textBaseline = 'middle';
    const yStep = Math.max(1, Math.floor(trials.length / 8));
    trials.forEach((t, row) => {
      if (row % yStep === 0 || row === trials.length - 1)
        ctx.fillText(String(t.epoch_index != null ? t.epoch_index : row), plot.x - 4, plot.y + row * cellH + cellH / 2);
      (t.log_proba || []).forEach((v, col) => {
        const tNorm = (v - minL) / range;
        ctx.fillStyle = `rgba(42,117,173,${0.12 + tNorm * 0.88})`;
        ctx.fillRect(plot.x + col * cellW + 1, plot.y + row * cellH + 1, cellW - 2, cellH - 2);
      });
      if (t.is_misclassified) {
        ctx.strokeStyle = '#ff6b6b';
        ctx.lineWidth = 1;
        ctx.strokeRect(plot.x, plot.y + row * cellH, plot.w, cellH);
      }
    });
    ctx.textAlign = 'left';
    ctx.fillStyle = '#aaa';
    ctx.font = m.tick + 'px system-ui, sans-serif';
    ctx.fillText('min ' + minL.toFixed(2), plot.x + plot.w - 90, h - m.tick - 4);
    ctx.fillText('max ' + maxL.toFixed(2), plot.x + plot.w - 44, h - m.tick - 4);
  }

  function canvasReady(canvas) {
    const box = canvas && canvas.parentElement;
    return box && box.clientWidth >= 48 && box.clientHeight >= 48;
  }

  global.NbQdaViz = {
    renderTab(index, state, canvas, opts) {
      if (!canvasReady(canvas)) return;
      destroyPaneCharts(canvas);
      const vizKeys = [
        'gaussian_viz',
        'confusion_matrix_viz',
        'covariance_scatter_viz',
        'roc_curve_viz',
        'log_proba_trials_viz',
        'feature_importance_viz',
        'calibration_viz'
      ];
      const key = vizKeys[index];
      const viz = state && state[key];
      opts = opts || {};
      if (index === 0) {
        if (viz) {
          viz._featureIndex = opts.featureIndex || 0;
          renderGaussian(canvas, viz, opts.showEmpirical !== false);
        } else {
          const L = layoutCanvas(canvas);
          if (L) drawNoData(L.ctx, L.w, L.h, 'Train to see distributions');
        }
      } else if (index === 1) renderConfusion(canvas, viz);
      else if (index === 2) renderCovariance(canvas, viz);
      else if (index === 3) renderRoc(canvas, viz);
      else if (index === 4) renderLogProba(canvas, viz);
      else if (index === 5) renderFeatureBars(canvas, viz);
      else if (index === 6) renderCalibration(canvas, viz);
    },
    afterLayout(canvas) {
      const prefix = panePrefix(canvas) + '::';
      Object.keys(charts).forEach(k => {
        if (k.indexOf(prefix) === 0) scheduleChartResize(charts[k]);
      });
    },
    destroyAll: destroyAllCharts
  };
})(typeof window !== 'undefined' ? window : globalThis);
