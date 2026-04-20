import mne, numpy as np, os, json
from collections import defaultdict

fs_path = mne.datasets.fetch_fsaverage(verbose=False)
coords, tris = mne.read_surface(os.path.join(fs_path, 'surf', 'lh.seghead'))
coords -= coords.mean(axis=0)
coords /= np.linalg.norm(coords, axis=1).max()
verts = coords.copy()

level = 0.1
yr = verts[:, 1]
SNAP = 5e-5

def snap(pt):
    return (round(pt[0]/SNAP)*SNAP, round(pt[1]/SNAP)*SNAP)

segments = []
for tri in tris:
    i0, i1, i2 = tri
    pts = []
    for ia, ib in [(i0,i1),(i1,i2),(i2,i0)]:
        ya, yb = yr[ia], yr[ib]
        if (ya <= level < yb) or (yb <= level < ya):
            t = (level - ya) / (yb - ya)
            p = verts[ia] + t * (verts[ib] - verts[ia])
            pts.append((float(p[0]), float(p[2])))
    if len(pts) == 2:
        segments.append((snap(pts[0]), snap(pts[1])))

adj = defaultdict(list)
for i, (a, b) in enumerate(segments):
    adj[a].append((i, b))
    adj[b].append((i, a))

visited = set()
chains = []
for start in range(len(segments)):
    if start in visited:
        continue
    chain = []
    seg = start
    cur = segments[start][0]
    while seg not in visited:
        visited.add(seg)
        a, b = segments[seg]
        nxt = b if cur == a else a
        chain.append(list(nxt))
        nxt_seg = next((i for i, _ in adj[nxt] if i not in visited), None)
        if nxt_seg is None:
            break
        seg = nxt_seg
        cur = nxt
    if len(chain) > 15:
        chains.append(chain)

main = max(chains, key=len)
pts_arr = np.array(main)
print(f'Contour y=0.1: {len(main)} points')
print(f'z range (avant/arriere): {pts_arr[:,1].min():.3f} to {pts_arr[:,1].max():.3f}')
print(f'x range (gauche/droite): {pts_arr[:,0].min():.3f} to {pts_arr[:,0].max():.3f}')

with open('/tmp/contour_test.json', 'w') as f:
    json.dump([[p[0], p[1]] for p in main], f)
print('Saved to /tmp/contour_test.json')

