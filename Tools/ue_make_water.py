"""Nadi ke paani ka patta (ribbon) aur jharne ki chadar ke mesh banata hai -> Saved/Water/*.obj  (cm, Z upar)"""
import os, json, math, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_5km"))
OUT = os.path.join(ROOT, "Saved", "Water"); os.makedirs(OUT, exist_ok=True)
h = np.load(os.path.join(SRC, "height_m.npy")); HH = h.shape[0] // 2; L = json.load(open(os.path.join(SRC, "Slice_1km_Layout.json")))
SM = float(L.get("metres_per_px", 1.0))
def hz(x, y):
    x, y = x / SM, y / SM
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
# ---- nadiyan: har nadi ki beech ki rekha ko ghana karke, har bindu par tal + 0.6 m paani ----
RIV = L.get("rivers_cm") or [L["river_cm"]]; JH = L.get("jharne") or [{"x": L["poi_cm"]["Jharna"][0], "y": L["poi_cm"]["Jharna"][1], "pool_cm": L["pool_level_cm"], "top_cm": L["waterfall_top_cm"]}]
names = []
for ri, rv in enumerate(RIV):
    rp = [(p[0] / 100, p[1] / 100) for p in rv]; cen = []
    for a, b in zip(rp[:-1], rp[1:]):
        n = max(1, int(math.hypot(b[0] - a[0], b[1] - a[1]) / 4)); cen += [(a[0] + (b[0] - a[0]) * t / n, a[1] + (b[1] - a[1]) * t / n) for t in range(n)]
    cen.append(rp[-1])
    cen = [c for c in cen if all(math.hypot(c[0] - j["x"] / 100, c[1] - j["y"] / 100) > 30 for j in JH)]            # kund ke andar nahi
    zs = []; cur = hz(*cen[0]) + 0.6                                                                                # jahan se shuru, wahin ki zameen se thoda upar
    for x, y in cen: cur = min(cur, hz(x, y) + 0.6) if hz(x, y) < 60 else hz(x, y) + 0.5; cur = max(cur, L["water_level_cm"] / 100 + 0.02); zs.append(cur)
    T_ = [i / (len(cen) - 1) for i in range(len(cen))]; wide = SM > 2
    V = ribbon(f"SM_KR_Nadi_{ri + 1}", cen, [(((12 + 12 * t) if wide else (9 + 7 * t)) * 0.5 + 4.0 + 4.0 * t) if zs[0] < 60 else 5.0 for t in T_], zs, 6.0); names.append(f"SM_KR_Nadi_{ri + 1}")
    print("nadi", ri + 1, "points", len(cen), "z", round(zs[0], 1), "->", round(zs[-1], 1))
json.dump({"rivers": names, "jharne": JH}, open(os.path.join(OUT, "water.json"), "w"))
