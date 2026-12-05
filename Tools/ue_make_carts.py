"""Har gaon ke bahar raste par bail-gaadi + aage do jote hue bhains -> Saved/carts.json"""
import os, json, math, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_5km"))
h = np.load(os.path.join(SRC, "height_m.npy")); L = json.load(open(os.path.join(SRC, "Slice_1km_Layout.json"))); HH = h.shape[0] // 2; SM = float(L.get("metres_per_px", 1.0))
def z(x, y): return float(h[int(round(y / SM)) + HH, int(round(x / SM)) + HH])
roads = [[(p[0] / 100, p[1] / 100) for p in r] for r in L["roads_cm"].values()]
out = []
for vi, (vn, vx, vy, vr) in enumerate(L["villages_cm"]):
    cx, cy, R = vx / 100, vy / 100, vr / 100; got = 0
    for r in roads:
        for i in range(1, len(r) - 1):
            d = math.hypot(r[i][0] - cx, r[i][1] - cy)
            if R + 15 < d < R + 60:
                (x0, y0), (x1, y1) = r[i - 1], r[i + 1]; ang = math.atan2(y1 - y0, x1 - x0)
                if math.hypot(x1 - cx, y1 - cy) < math.hypot(x0 - cx, y0 - cy): ang += math.pi          # gaadi gaon ki taraf ja rahi hai
                nx, ny = -math.sin(ang), math.cos(ang); x, y = r[i][0] + nx * 3.2, r[i][1] + ny * 3.2      # raste ke kinare
                if any(math.hypot(x - c["x"] / 100, y - c["y"] / 100) < 40 for c in out): continue
                out.append({"x": round(x * 100), "y": round(y * 100), "z": round(z(x, y) * 100), "dir": round(math.degrees(ang), 1), "roof": (vi + got) % 2 == 1, "label": f"BailGaadi_{vi + 1}_{got + 1}"}); got += 1
                break
        if got >= (2 if vi == 0 else 1): break
json.dump(out, open(os.path.join(ROOT, "Saved", "carts.json"), "w")); print("carts", len(out), [c["label"] for c in out])
