import { memo, useCallback, useEffect, useMemo, useRef, useState } from 'react';
import {
  ReactFlow, ReactFlowProvider, Background, BackgroundVariant, Controls, MiniMap,
  Handle, Position, BaseEdge, getBezierPath, useNodesState, useEdgesState, useReactFlow,
} from '@xyflow/react';
import { animate } from 'motion';
import { LANE_COLOR, NODE_W, humanize, shortGear, signalLine, isSignalPort, nodeHeight } from './layout.js';

const LANE_LABEL = { signal: 'Signal', setting: 'Setting', construction: 'Construction' };
const LANE_HELP = {
  signal: 'Works on the recording itself. Sits on the signal line.',
  setting: 'Holds or computes a value. Feeds an operation by a data wire.',
  construction: 'Builds an object, such as a filter kernel, used by an operation.',
};

const GearNode = memo(function GearNode({ data, selected }) {
  const { inst, gear, ports } = data;
  const rows = Math.max(ports.inputs.length, ports.outputs.length, 1);
  const hasAuto = gear?.params?.some((p) => p.default === 'auto');
  return (
    <div className={'gn' + (selected ? ' is-sel' : '')} style={{ '--lane': LANE_COLOR[inst.lane], width: NODE_W, height: nodeHeight(ports) }}>
      <div className="gn-head">
        <span className="gn-dot" />
        <span className="gn-title">{inst.gear.endsWith('library_call') ? inst.role : humanize(inst.id)}</span>
      </div>
      <div className="gn-sub">{shortGear(inst.gear)}</div>
      <div className="gn-ports" style={{ height: rows * 22 + 8 }}>
        {ports.inputs.map((p, k) => (
          <div key={'i' + p} className="gn-port in" style={{ top: k * 22 }}>
            <Handle type="target" position={Position.Left} id={p} className={isSignalPort(p) ? 'h-sig' : 'h-data'} />
            <span>{p}</span>
          </div>
        ))}
        {ports.outputs.map((p, k) => (
          <div key={'o' + p} className="gn-port out" style={{ top: k * 22 }}>
            <span>{p}</span>
            <Handle type="source" position={Position.Right} id={p} className={isSignalPort(p) ? 'h-sig' : 'h-data'} />
          </div>
        ))}
      </div>
      <div className="gn-foot">
        <span>{LANE_LABEL[inst.lane]}</span>
        {gear?.scope === 'allChannels' && <span>all channels</span>}
        {hasAuto && <span className="gn-auto">auto</span>}
      </div>
    </div>
  );
});

function FlowEdge({ id, sourceX, sourceY, targetX, targetY, sourcePosition, targetPosition, data, selected }) {
  const [path] = getBezierPath({ sourceX, sourceY, targetX, targetY, sourcePosition, targetPosition, curvature: 0.35 });
  const color = LANE_COLOR[data.lane] || '#8d8d8d';
  const sig = data.signal;
  const on = selected || data.hot;
  return (
    <>
      <BaseEdge id={id} path={path} style={{ stroke: color, strokeWidth: sig ? 2.25 : 1.4, opacity: on ? 1 : sig ? 0.9 : 0.55,
        strokeDasharray: sig ? undefined : '5 4', filter: on ? `drop-shadow(0 0 6px ${color})` : undefined }} />
      {sig && (
        <circle r="3.2" fill="#fff" style={{ filter: `drop-shadow(0 0 5px ${color})` }}>
          <animateMotion dur={`${2.2 + (data.k % 5) * 0.25}s`} repeatCount="indefinite" path={path} />
        </circle>
      )}
    </>
  );
}

const nodeTypes = { gear: GearNode };
const edgeTypes = { flow: FlowEdge };

function build(card, gears, layout) {
  const nodes = card.instances.map((i) => ({
    id: i.id, type: 'gear', position: { x: layout.pos[i.id].x, y: layout.pos[i.id].y },
    data: { inst: i, gear: gears[i.gear], ports: layout.ports[i.id] },
  }));
  const laneOf = Object.fromEntries(card.instances.map((i) => [i.id, i.lane]));
  const edges = card.wires.map((w, k) => ({
    id: 'w' + k, source: w.from, target: w.to, sourceHandle: w.fromPort, targetHandle: w.toPort, type: 'flow',
    data: { lane: laneOf[w.from], signal: isSignalPort(w.fromPort) && isSignalPort(w.toPort), k, hot: false },
  }));
  return { nodes, edges };
}

function Inspector({ card, gears, selected, onPick }) {
  if (!selected) {
    const line = signalLine(card);
    const lanes = {};
    card.instances.forEach((i) => { lanes[i.lane] = (lanes[i.lane] || 0) + 1; });
    return (
      <div className="gi">
        <div className="gi-eyebrow">{card.family}</div>
        <h3>{card.name}</h3>
        <code className="gi-id">{card.id}</code>
        <p className="gi-text">Every operation that changes the result is a gear. Click one to see what it does, its settings and the rule it uses when a value is left on auto. Drag gears to move them.</p>
        <div className="gi-label">Signal line</div>
        <ol className="gi-line">{line.map((id) => {
          const inst = card.instances.find((i) => i.id === id);
          return <li key={id}><button onClick={() => onPick(id)}>{inst?.gear.endsWith('library_call') ? inst.role : humanize(id)}</button></li>;
        })}</ol>
        <div className="gi-label">Gears by lane</div>
        <ul className="gi-lanes">{Object.entries(lanes).map(([l, n]) => (
          <li key={l} style={{ '--c': LANE_COLOR[l] }}><b>{n}</b> {LANE_LABEL[l]}<span>{LANE_HELP[l]}</span></li>
        ))}</ul>
      </div>
    );
  }
  const inst = card.instances.find((i) => i.id === selected);
  const gear = gears[inst.gear] || {};
  const label = (id) => { const x = card.instances.find((i) => i.id === id); return x?.gear.endsWith('library_call') ? x.role : humanize(id); };
  const ins = card.wires.filter((w) => w.to === selected);
  const outs = card.wires.filter((w) => w.from === selected);
  return (
    <div className="gi" key={selected}>
      <button className="gi-back" onClick={() => onPick(null)}>&larr; {card.name}</button>
      <div className="gi-eyebrow" style={{ color: LANE_COLOR[inst.lane] }}>{LANE_LABEL[inst.lane]} gear</div>
      <h3>{inst.gear.endsWith('library_call') ? inst.role : humanize(inst.id)}</h3>
      <code className="gi-id">{inst.gear}</code>
      <div className="gi-chips">
        <span>{gear.nature}</span>
        <span>{gear.scope === 'allChannels' ? 'all channels at once' : 'one channel at a time'}</span>
        {inst.role && !inst.gear.endsWith('library_call') && <span>role: {inst.role}</span>}
      </div>
      {gear.summary && <p className="gi-text">{gear.summary}</p>}
      {gear.params?.length > 0 && <>
        <div className="gi-label">Settings</div>
        <dl className="gi-params">{gear.params.map((p) => (
          <div key={p.key}>
            <dt><code>{p.key}</code><span>{p.type}</span></dt>
            <dd>default <b>{p.default || ', '}</b>{p.unit ? ` ${p.unit}` : ''}</dd>
            {p.auto && <dd className="gi-auto">{p.auto}</dd>}
          </div>
        ))}</dl>
      </>}
      {ins.length > 0 && <>
        <div className="gi-label">Receives</div>
        <ul className="gi-wires">{ins.map((w, k) => <li key={k}><button onClick={() => onPick(w.from)}>{label(w.from)}</button><code>{w.fromPort} &rarr; {w.toPort}</code></li>)}</ul>
      </>}
      {outs.length > 0 && <>
        <div className="gi-label">Sends</div>
        <ul className="gi-wires">{outs.map((w, k) => <li key={k}><button onClick={() => onPick(w.to)}>{label(w.to)}</button><code>{w.fromPort} &rarr; {w.toPort}</code></li>)}</ul>
      </>}
    </div>
  );
}

function Canvas({ card, gears, layout, onClose }) {
  const initial = useMemo(() => build(card, gears, layout), [card, gears, layout]);
  const [nodes, setNodes, onNodesChange] = useNodesState(initial.nodes);
  const [edges, setEdges, onEdgesChange] = useEdgesState(initial.edges);
  const [sel, setSel] = useState(null);
  const rf = useReactFlow();
  const narrow = typeof window !== 'undefined' && window.innerWidth < 900;

  const pick = useCallback((id) => {
    setSel(id);
    setNodes((ns) => ns.map((n) => ({ ...n, selected: n.id === id })));
    setEdges((es) => es.map((e) => ({ ...e, data: { ...e.data, hot: !!id && (e.source === id || e.target === id) } })));
    if (id) {
      const n = rf.getNode(id);
      if (n) rf.setCenter(n.position.x + NODE_W / 2 + (narrow ? 0 : 140), n.position.y + 60, { zoom: Math.max(rf.getZoom(), 0.9), duration: 600 });
    }
  }, [rf, setNodes, setEdges, narrow]);

  const rearrange = useCallback(() => {
    const from = Object.fromEntries(rf.getNodes().map((n) => [n.id, { ...n.position }]));
    animate(0, 1, {
      type: 'spring', stiffness: 170, damping: 24,
      onUpdate: (t) => setNodes((ns) => ns.map((n) => {
        const a = from[n.id], b = layout.pos[n.id];
        return { ...n, position: { x: a.x + (b.x - a.x) * t, y: a.y + (b.y - a.y) * t } };
      })),
      onComplete: () => rf.fitView({ padding: 0.14, duration: 500 }),
    });
  }, [rf, setNodes, layout]);

  useEffect(() => {
    const k = (e) => { if (e.key === 'Escape') { sel ? pick(null) : onClose(); } };
    window.addEventListener('keydown', k);
    return () => window.removeEventListener('keydown', k);
  }, [sel, pick, onClose]);

  return (
    <div className="gp-body">
      <div className="gp-canvas">
        <ReactFlow
          nodes={nodes} edges={edges} onNodesChange={onNodesChange} onEdgesChange={onEdgesChange}
          nodeTypes={nodeTypes} edgeTypes={edgeTypes} colorMode="dark"
          onNodeClick={(_, n) => pick(n.id)} onPaneClick={() => pick(null)}
          fitView fitViewOptions={{ padding: 0.06, maxZoom: 1.1 }} minZoom={0.2} maxZoom={2.2}
          nodesConnectable={false} proOptions={{ hideAttribution: true }}
          defaultEdgeOptions={{ type: 'flow' }}
        >
          <Background variant={BackgroundVariant.Dots} gap={22} size={1.2} color="#3d3d3d" />
          <MiniMap pannable zoomable nodeColor={(n) => LANE_COLOR[n.data.inst.lane]} nodeStrokeWidth={0}
            maskColor="rgba(0,0,0,.55)" style={{ background: '#161616', width: 168, height: 112 }} />
          <Controls showInteractive={false} />
        </ReactFlow>
        <div className="gp-tools">
          <button onClick={rearrange} title="Put every gear back in place">Re-arrange</button>
          <button onClick={() => rf.fitView({ padding: 0.14, duration: 500 })}>Fit</button>
        </div>
      </div>
      <aside className="gp-side"><Inspector card={card} gears={gears} selected={sel} onPick={pick} /></aside>
    </div>
  );
}

export function Panel({ card, gears, layout, onClose }) {
  return (
    <div className="gp">
      <header className="gp-head">
        <button className="gp-close-l" onClick={onClose} aria-label="Back to all cards">
          <svg viewBox="0 0 16 16" width="16" height="16"><path d="M10.6 3.4 6 8l4.6 4.6-1 1L4 8l5.6-5.6z" fill="currentColor" /></svg>
          <span>All cards</span>
        </button>
        <div className="gp-title">
          <span className="gp-fam">{card.family}</span>
          <h2>{card.name} <em>gears</em></h2>
        </div>
        <div className="gp-legend">
          {Object.keys(LANE_COLOR).map((l) => <span key={l} style={{ '--c': LANE_COLOR[l] }}>{LANE_LABEL[l]}</span>)}
        </div>
        <button className="gp-x" onClick={onClose} aria-label="Close">
          <svg viewBox="0 0 16 16" width="16" height="16"><path d="M12 4.7 11.3 4 8 7.3 4.7 4 4 4.7 7.3 8 4 11.3l.7.7L8 8.7l3.3 3.3.7-.7L8.7 8z" fill="currentColor" /></svg>
        </button>
      </header>
      <ReactFlowProvider><Canvas card={card} gears={gears} layout={layout} onClose={onClose} /></ReactFlowProvider>
    </div>
  );
}
