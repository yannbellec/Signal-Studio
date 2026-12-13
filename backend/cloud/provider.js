/* ============================================================
   backend/cloud/provider.js - the company that rents the machines

   Everything that talks to RunPod is in this file, behind four
   functions: createMachine, machineStatus, destroyMachine and
   prices. Changing provider means writing these four again, and
   nothing else.

   CLOUD_PROVIDER=mock replaces RunPod with a fake that answers at
   once. Tests use it, and it lets the whole flow be tried before
   the RunPod account exists. With no RUNPOD_API_KEY and no
   CLOUD_PROVIDER, starting a machine is refused with a clear
   message instead.

   RunPod documentation:
     REST     https://docs.runpod.io/api-reference/pods/POST/pods
     GraphQL  https://docs.runpod.io/sdks/graphql/manage-pods
   ============================================================ */
import { EU_DATACENTERS, IMAGES, setting } from './config.js';

const REST = 'https://rest.runpod.io/v1';
const GRAPHQL = 'https://api.runpod.io/graphql';

export function providerName(env) {
  const p = setting(env, 'CLOUD_PROVIDER', '');
  if (p) return p;
  return env && env.RUNPOD_API_KEY ? 'runpod' : 'none';
}

export class ProviderError extends Error {
  constructor(message, { status = 502, retry = false } = {}) {
    super(message); this.status = status; this.retry = retry;
  }
}

function datacenters(env) {
  const v = setting(env, 'CLOUD_DATACENTERS', '');
  return v ? v.split(',').map(s => s.trim()).filter(Boolean) : EU_DATACENTERS;
}

function imageFor(env, machine) {
  return machine.image === 'gpu'
    ? setting(env, 'CLOUD_IMAGE_GPU', IMAGES.gpu)
    : setting(env, 'CLOUD_IMAGE_CPU', IMAGES.cpu);
}

async function runpod(env, method, path, body) {
  let r;
  try {
    r = await fetch(REST + path, {
      method,
      headers: { authorization: 'Bearer ' + env.RUNPOD_API_KEY, 'content-type': 'application/json' },
      body: body ? JSON.stringify(body) : undefined,
    });
  } catch (e) {
    throw new ProviderError('The machine provider could not be reached.', { retry: true });
  }
  const text = await r.text();
  let data = null;
  try { data = text ? JSON.parse(text) : null; } catch { data = { raw: text }; }
  if (!r.ok) {
    if (r.status === 404 && method !== 'POST') return null;
    const msg = (data && (data.error || data.message)) || text || ('HTTP ' + r.status);
    // RunPod answers with an error when no machine of that type is
    // free in the chosen data centres. The user can pick another.
    const none = /no (longer any )?(instances|gpu|machines?) (currently )?available|insufficient|not enough/i.test(String(msg));
    throw new ProviderError(none ? 'No machine of this type is free right now in Europe. Try another machine or try again in a few minutes.'
                                 : 'The machine provider refused the request: ' + String(msg).slice(0, 200),
                            { status: none ? 409 : 502, retry: !none });
  }
  return data;
}

/* env passed to the machine: what the agent inside needs to
   find its session, prove who it is and accept the user. */
export async function createMachine(env, { session, machine, agentToken, connectSecret, apiBase }) {
  const kind = providerName(env);
  const podEnv = {
    SS_SESSION_ID: session.id,
    SS_AGENT_TOKEN: agentToken,
    SS_CONNECT_SECRET: connectSecret,
    SS_API_BASE: apiBase,
    SS_MODE: session.mode,
    SS_WAIT_FOR: session.wait_for || '',
    SS_MACHINE: machine.id,
  };
  if (kind === 'mock') {
    // Tests read what a real machine would receive.
    if (Array.isArray(globalThis.__cloudMockPods)) globalThis.__cloudMockPods.push(podEnv);
    return { podId: 'mock-' + session.id.slice(0, 8), connectBase: apiBase.replace(/\/api\/cloud$/, '') + '/cloud/session/mock/' };
  }
  if (kind !== 'runpod') {
    throw new ProviderError('Cloud machines are not configured on this server yet.', { status: 503 });
  }
  const body = {
    name: 'ss-' + session.id.slice(0, 8),
    imageName: imageFor(env, machine),
    cloudType: 'SECURE',
    computeType: machine.kind === 'gpu' ? 'GPU' : 'CPU',
    dataCenterIds: datacenters(env),
    dataCenterPriority: 'availability',
    containerDiskInGb: parseInt(setting(env, 'CLOUD_DISK_GB', '60'), 10),
    volumeInGb: 0,
    ports: ['8080/http'],
    env: podEnv,
    interruptible: false,
  };
  if (machine.kind === 'gpu') {
    body.gpuTypeIds = [machine.gpu_type_id];
    body.gpuCount = 1;
    body.gpuTypePriority = 'availability';
    // The GPU image ships PyTorch built for CUDA 12.8: only hosts whose
    // driver supports it are accepted.
    body.allowedCudaVersions = setting(env, 'CLOUD_CUDA_VERSIONS', '12.8,12.9,13.0').split(',').map(s => s.trim()).filter(Boolean);
  } else {
    body.cpuFlavorIds = [machine.cpu_flavor || 'cpu5c'];
    body.vcpuCount = machine.vcpu || 8;
  }
  if (env.RUNPOD_REGISTRY_AUTH_ID) body.containerRegistryAuthId = env.RUNPOD_REGISTRY_AUTH_ID;
  const pod = await runpod(env, 'POST', '/pods', body);
  if (!pod || !pod.id) throw new ProviderError('The machine provider did not return a machine id.');
  return { podId: pod.id, connectBase: `https://${pod.id}-8080.proxy.runpod.net/` };
}

/* 'running' | 'starting' | 'gone' */
export async function machineStatus(env, podId) {
  const kind = providerName(env);
  if (kind === 'mock') return podId.startsWith('mock-gone') ? 'gone' : 'running';
  if (kind !== 'runpod') return 'gone';
  const pod = await runpod(env, 'GET', '/pods/' + encodeURIComponent(podId));
  if (!pod) return 'gone';
  const s = String(pod.desiredStatus || pod.status || '').toUpperCase();
  if (s === 'RUNNING') return 'running';
  if (s === 'EXITED' || s === 'TERMINATED' || s === 'DEAD') return 'gone';
  return 'starting';
}

/* Terminates the machine and its disk. Billing on RunPod stops
   here. Safe to call twice. */
export async function destroyMachine(env, podId) {
  if (!podId) return true;
  const kind = providerName(env);
  if (kind === 'mock') return true;
  if (kind !== 'runpod') return false;
  await runpod(env, 'DELETE', '/pods/' + encodeURIComponent(podId));
  return true;
}

export function connectUrl(env, session, token) {
  if (providerName(env) === 'mock' || String(session.pod_id).startsWith('mock-')) {
    return '/cloud/session/?mock=' + encodeURIComponent(session.id);
  }
  return `https://${session.pod_id}-8080.proxy.runpod.net/_ss/login?t=${encodeURIComponent(token)}`;
}

/* Current Secure Cloud prices and stock for each GPU type, in US
   dollars per hour. CPU machines have no price in this answer, so
   their cost stays the one in the table. */
let STOCK = { at: 0, data: null };

export async function prices(env, { fresh = false } = {}) {
  const kind = providerName(env);
  if (kind === 'mock') return { 'NVIDIA RTX A4000': { cost: 0.25, stock: 'High' } };
  if (kind !== 'runpod') return null;
  if (!fresh && STOCK.data && Date.now() - STOCK.at < 60000) return STOCK.data;
  const query = `query { gpuTypes { id displayName memoryInGb securePrice
    lowestPrice(input: { gpuCount: 1, secureCloud: true }) { uninterruptablePrice stockStatus } } }`;
  let r;
  try {
    r = await fetch(GRAPHQL, {
      method: 'POST',
      headers: { authorization: 'Bearer ' + env.RUNPOD_API_KEY, 'content-type': 'application/json' },
      body: JSON.stringify({ query }),
    });
  } catch { return STOCK.data; }
  if (!r.ok) return STOCK.data;
  const j = await r.json().catch(() => null);
  const out = {};
  for (const g of (j && j.data && j.data.gpuTypes) || []) {
    const lp = g.lowestPrice || {};
    const cost = Number(lp.uninterruptablePrice || g.securePrice || 0);
    out[g.id] = { cost: cost || null, stock: lp.stockStatus || null, memory: g.memoryInGb };
  }
  STOCK = { at: Date.now(), data: out };
  return out;
}
