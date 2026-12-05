"""Kinare ke charon taraf samundar ki awaaz ke bindu -> Saved/sea_points.json"""
import os, json, math, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
L_ = json.load(open(os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_5km"), "Slice_1km_Layout.json"))); SM = float(L_.get("metres_per_px", 1.0))
h = np.load(os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_5km"), "height_m.npy")); HH = h.shape[0] // 2; pts = []
for k in range(24):
    a = 2 * math.pi * k / 24
    for r in range(250, int(HH * SM), 6):
        x, y = r * math.cos(a), r * math.sin(a); ix_, iy_ = int(x / SM), int(y / SM)
        if abs(ix_) > HH - 4 or abs(iy_) > HH - 4 or h[iy_ + HH, ix_ + HH] < -4.0: pts.append([round(x * 100), round(y * 100), -300]); break
json.dump(pts, open(os.path.join(ROOT, "Saved", "sea_points.json"), "w")); print("sea points", len(pts))
