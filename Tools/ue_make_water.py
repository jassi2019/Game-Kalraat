"""Nadi ke paani ka patta (ribbon) aur jharne ki chadar ke mesh banata hai -> Saved/Water/*.obj  (cm, Z upar)"""
import os, json, math, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_1km"))
OUT = os.path.join(ROOT, "Saved", "Water"); os.makedirs(OUT, exist_ok=True)
h = np.load(os.path.join(SRC, "height_m.npy")); HH = h.shape[0] // 2; L = json.load(open(os.path.join(SRC, "Slice_1km_Layout.json")))
def hz(x, y):
    x = min(max(x, -(HH - 1.0)), HH - 1.0); y = min(max(y, -(HH - 1.0)), HH - 1.0); x0, y0 = int(math.floor(x)), int(math.floor(y)); fx, fy = x - x0, y - y0
    g = lambda a, b: float(h[min(b + HH, 2 * HH), min(a + HH, 2 * HH)])
    return g(x0, y0) * (1 - fx) * (1 - fy) + g(x0 + 1, y0) * fx * (1 - fy) + g(x0, y0 + 1) * (1 - fx) * fy + g(x0 + 1, y0 + 1) * fx * fy
def write(name, V, UV, F):
    with open(os.path.join(OUT, name + ".obj"), "w") as f:
        f.write("o %s\n" % name)
        for p in V: f.write("v %.1f %.1f %.1f\n" % (p[0] * 100, p[1] * 100, p[2] * 100))
        for u in UV: f.write("vt %.4f %.4f\n" % u)
        for q in F: f.write("f " + " ".join(f"{i + 1}/{i + 1}" for i in q) + "\n")
def ribbon(name, centre, halfw, zs, uscale):
    V, UV, F = [], [], []; dist = 0.0
    for i, (x, y) in enumerate(centre):
        a = centre[max(i - 1, 0)]; b = centre[min(i + 1, len(centre) - 1)]; tx, ty = b[0] - a[0], b[1] - a[1]; n = math.hypot(tx, ty) or 1.0
        nx, ny = -ty / n, tx / n
        if i: dist += math.hypot(x - centre[i - 1][0], y - centre[i - 1][1])
        V += [(x + nx * halfw[i], y + ny * halfw[i], zs[i]), (x - nx * halfw[i], y - ny * halfw[i], zs[i])]; UV += [(dist / uscale, 0.0), (dist / uscale, 1.0)]
        if i: k = 2 * i; F.append((k - 2, k - 1, k + 1, k))
    write(name, V, UV, F); return V
# ---- nadi: beech ki rekha ko ghana karke, har bindu par tal + 0.55 m paani ----
rp = [(p[0] / 100, p[1] / 100) for p in L["river_cm"]]
cen = []
for a, b in zip(rp[:-1], rp[1:]):
    n = max(1, int(math.hypot(b[0] - a[0], b[1] - a[1]) / 3))
    cen += [(a[0] + (b[0] - a[0]) * t / n, a[1] + (b[1] - a[1]) * t / n) for t in range(n)]
cen.append(rp[-1])
jx, jy = L["poi_cm"]["Jharna"][0] / 100, L["poi_cm"]["Jharna"][1] / 100
cen = [c for c in cen if math.hypot(c[0] - jx, c[1] - jy) > 18]
zs = []; cur = L["pool_level_cm"] / 100
for x, y in cen:
    cur = min(cur, hz(x, y) + 0.55); cur = max(cur, L["water_level_cm"] / 100 + 0.02); zs.append(cur)     # neeche ki taraf hi bahe, samundar se neeche na jaye
T = [i / (len(cen) - 1) for i in range(len(cen))]
V = ribbon("SM_KR_Nadi", cen, [(9 + 7 * t) * 0.5 + 3.0 + 3.0 * t for t in T], zs, 6.0)
print("nadi points", len(cen), "z", round(zs[0], 1), "->", round(zs[-1], 1), "x", round(min(v[0] for v in V)), round(max(v[0] for v in V)), "y", round(min(v[1] for v in V)), round(max(v[1] for v in V)))
# ---- jharna: kund ke uttar ki chattan ki shakal par bichhi chadar ----
pool = L["pool_level_cm"] / 100; prof = []
y = jy - 12.0
while y > jy - 80:
    z = hz(jx, y)
    if z > pool - 0.3: prof.append((y, z))
    if z > 58: break
    y -= 0.5
prof = prof[::-1]                                   # upar se neeche
top_y, top_z = prof[0]
pts = [(jx, top_y - 10 + i, max(hz(jx, top_y - 10 + i), top_z) + 0.25) for i in range(0, 10, 2)]            # upar se aati dhara
pts += [(jx, yy + 0.9 + 0.012 * (top_z - zz), zz + 0.45) for yy, zz in prof]                                  # girti chadar (chattan se thoda bahar)
pts.append((jx, prof[-1][0] + 2.5, pool - 0.3))
V2 = ribbon("SM_KR_Jharna", [(p[0], p[1]) for p in pts], [4.2 + 1.2 * (i / len(pts)) for i in range(len(pts))], [p[2] for p in pts], 9.0)
print("jharna points", len(pts), "top", round(top_z, 1), "pool", pool, "y", round(pts[0][1], 1), "->", round(pts[-1][1], 1))
json.dump({"mist": [jx * 100, (prof[-1][0] + 2) * 100, pool * 100]}, open(os.path.join(OUT, "water.json"), "w"))
