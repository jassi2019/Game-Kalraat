"""Kinare ke charon taraf samundar ki awaaz ke bindu -> Saved/sea_points.json"""
import os, json, math, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
h = np.load(os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_1km"), "height_m.npy")); HH = h.shape[0] // 2; pts = []
for k in range(16):
    a = 2 * math.pi * k / 16
    for r in range(250, HH, 3):
        x, y = int(r * math.cos(a)), int(r * math.sin(a))
        if abs(x) > HH - 4 or abs(y) > HH - 4 or h[y + HH, x + HH] < -4.0: pts.append([x * 100, y * 100, -300]); break
json.dump(pts, open(os.path.join(ROOT, "Saved", "sea_points.json"), "w")); print("sea points", len(pts))
