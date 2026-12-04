"""Purana Gaon + ghat + mandir ke liye cheezon ki jagah nikalta hai -> Saved/village.json
Run: python Tools/ue_make_village.py   phir editor mein Tools/ue_apply_village.py (bridge se)
"""
import os, json, math, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_1km"))
h = np.load(os.path.join(SRC, "height_m.npy")).astype(np.float32)
L = json.load(open(os.path.join(SRC, "Slice_1km_Layout.json")))
rng = np.random.default_rng(11)
def z(x, y): return float(h[int(round(y)) + 504, int(round(x)) + 504])
roads = [np.array(v, float) / 100 for v in L["roads_cm"].values()]
def road_dist(x, y): return min(float(np.min(np.hypot(r[:, 0] - x, r[:, 1] - y))) for r in roads)
K = "/Game/African_slums_of_Kibera/Mesh/"
items = []
def add(asset, x, y, yaw, scale=1.0, dz=0.0, label=""): items.append({"asset": asset, "x": round(x * 100), "y": round(y * 100), "z": round((z(x, y) + dz) * 100), "yaw": round(yaw, 1), "scale": scale, "label": label})

# --- Purana Gaon: ghar ek-doosre se door, raste se hat kar, chehra gaon ke beech ki taraf ---
PO = {k: (v[0] / 100, v[1] / 100) for k, v in L["poi_cm"].items()}
cx, cy = PO["PuranaGaon"]; placed = []
for _ in range(4000):
    if len(placed) >= 22: break
    r = rng.uniform(14, 52); t = rng.uniform(0, 2 * math.pi); x, y = cx + r * math.cos(t), cy + r * math.sin(t)
    if road_dist(x, y) < 9 or any(math.hypot(x - px, y - py) < 17 for px, py in placed): continue
    if abs(z(x + 5, y) - z(x - 5, y)) > 0.9 or abs(z(x, y + 5) - z(x, y - 5)) > 0.9: continue
    placed.append((x, y)); n = int(rng.integers(1, 8))
    yaw = math.degrees(math.atan2(cy - y, cx - x)) + rng.uniform(-25, 25)
    add(f"{K}Houses/SM_House_0{n}", x, y, yaw, 1.0, -0.15, f"House_{len(placed):02d}")
    add(f"{K}Houses/SM_Props_0{n}", x, y, yaw, 1.0, -0.15, f"HouseProps_{len(placed):02d}")
# bijli ke khambe raste ke kinare
main = roads[0]
for i in range(2, len(main) - 1, 5):
    x, y = main[i]; dx, dy = main[i + 1] - main[i]; n = math.hypot(dx, dy)
    add(f"{K}Props/SM_electric_pole_0{1 + (i // 5) % 3}", x - dy / n * 4.5, y + dx / n * 4.5, math.degrees(math.atan2(dy, dx)), 1.0, -0.2, f"Pole_{i:02d}")
# lakdi/int ke dher gaon mein
for i in range(14):
    for _ in range(50):
        r = rng.uniform(8, 50); t = rng.uniform(0, 2 * math.pi); x, y = cx + r * math.cos(t), cy + r * math.sin(t)
        if road_dist(x, y) > 4 and all(math.hypot(x - px, y - py) > 9 for px, py in placed): break
    add(K + "Props/" + ["SM_stack_of_boards_01", "SM_stack_of_logs_01", "SM_bricklaying_01", "SM_stack_of_boards_02"][i % 4], x, y, rng.uniform(0, 360), 1.0, 0, f"Stack_{i:02d}")
# bail-gaadi raste par, gaon ke bahar
bx, by = main[8]; d = main[9] - main[8]
out = {"village": items, "cart": {"x": round(bx * 100), "y": round(by * 100), "z": round(z(bx, by) * 100), "yaw": round(math.degrees(math.atan2(d[1], d[0])), 1)},
       "mandir": {"x": round(PO["MandirHill"][0] * 100), "y": round(PO["MandirHill"][1] * 100), "z": round(z(*PO["MandirHill"]) * 100)}, "ghat": {"x": round(PO["EscapeGhat"][0] * 100), "y": round(PO["EscapeGhat"][1] * 100), "z": round(z(*PO["EscapeGhat"]) * 100)}}
# ghat ke paas paani ki sabse nazdeeki jagah (naav ke liye)
best = None
for a in np.linspace(0, 2 * math.pi, 72):
    for r in range(5, 90, 3):
        x, y = PO["EscapeGhat"][0] + r * math.cos(a), PO["EscapeGhat"][1] + r * math.sin(a)
        if abs(x) < 500 and abs(y) < 500 and z(x, y) < -4.6:
            if best is None or r < best[2]: best = (x, y, r, a)
            break
out["boat"] = {"x": round(best[0] * 100), "y": round(best[1] * 100), "yaw": round(math.degrees(best[3]) + 90, 1)}
json.dump(out, open(os.path.join(ROOT, "Saved", "village.json"), "w"))
print("houses", len(placed), "items", len(items), "boat", out["boat"], "mandir z", out["mandir"]["z"], "cart", out["cart"])
