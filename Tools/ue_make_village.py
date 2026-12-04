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

# --- Purana Gaon (mitti ka gaon): ghar ek-doosre se door, raste se hat kar, darwaza gaon ke beech (kuan) ki taraf ---
PO = {k: (v[0] / 100, v[1] / 100) for k, v in L["poi_cm"].items()}
cx, cy = PO["PuranaGaon"]; placed = []
FRONT = float(os.environ.get("KR_FRONT", "-90"))     # import ke baad mesh ka saamna +Y hai -> yaw mein -90
HOUSES = ["SM_Mud_House_A", "SM_Mud_House_B", "SM_Mud_House_C", "SM_Mud_House_D", "SM_Mud_House_F", "SM_Mud_Hut_Round", "SM_Mud_House_A", "SM_Mud_House_C", "SM_Mud_House_E", "SM_Mud_House_F", "SM_Mud_Hut_Round", "SM_Mud_Ruin"]
free = lambda x, y, r: road_dist(x, y) > 5 and all(math.hypot(x - px, y - py) > r + pr for px, py, pr in placed)
add("SM_Mud_Well", cx + 3, cy + 6, 20, 1.0, -0.05, "Kuan"); placed.append((cx + 3, cy + 6, 4))
for _ in range(6000):
    if len([p for p in placed if p[2] >= 7]) >= 24: break
    r = rng.uniform(13, 62); t = rng.uniform(0, 2 * math.pi); x, y = cx + r * math.cos(t), cy + r * math.sin(t)
    if road_dist(x, y) < 9 or not free(x, y, 8): continue
    if abs(z(x + 5, y) - z(x - 5, y)) > 0.8 or abs(z(x, y + 5) - z(x, y - 5)) > 0.8: continue
    n = len([p for p in placed if p[2] >= 7]); name = HOUSES[n % len(HOUSES)]; placed.append((x, y, 7.5))
    ang = math.degrees(math.atan2(cy - y, cx - x)); yaw = ang + FRONT + rng.uniform(-18, 18)
    add(name, x, y, yaw, 1.0, -0.22, f"Ghar_{n + 1:02d}")
    fx, fy = math.cos(math.radians(ang)), math.sin(math.radians(ang)); sx, sy = -fy, fx
    def near(d, side, asset, label, rot=None, dz=0.0):
        px, py = x + fx * d + sx * side, y + fy * d + sy * side
        if road_dist(px, py) > 3: add(asset, px, py, rng.uniform(0, 360) if rot is None else rot, 1.0, dz, f"{label}_{n + 1:02d}")
    if name != "SM_Mud_Ruin":
        if n % 2 == 0: near(7.5, 2.5, "SM_Mud_Charpai", "Charpai", yaw + rng.uniform(-30, 30))
        if n % 3 == 0: near(6.5, -3.5, "SM_Mud_Matke", "Matke")
        if n % 4 == 1: near(8.5, -1.0, "SM_Mud_Tulsi", "Tulsi", yaw)
        if n % 3 == 1: near(-1.0, 8.0, "SM_Mud_Haystack", "Bhoosa")
        if n % 5 == 2: near(0.5, -9.0, "SM_Mud_Shed", "PashuShala", yaw)
        if n % 2 == 1: near(-7.0, 0.0, "SM_Mud_Wall_6m", "Deewar", yaw, -0.05)
main = roads[0]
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
