"""Purana Gaon + ghat + mandir ke liye cheezon ki jagah nikalta hai -> Saved/village.json
Run: python Tools/ue_make_village.py   phir editor mein Tools/ue_apply_village.py (bridge se)
"""
import os, json, math, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_5km"))
h = np.load(os.path.join(SRC, "height_m.npy")).astype(np.float32); HH = h.shape[0] // 2
L = json.load(open(os.path.join(SRC, "Slice_1km_Layout.json")))
rng = np.random.default_rng(11)
SM = float(L.get("metres_per_px", 1.0))
def z(x, y): return float(h[int(round(y / SM)) + HH, int(round(x / SM)) + HH])
roads = [np.array(v, float) / 100 for v in L["roads_cm"].values()]
def road_dist(x, y): return min(float(np.min(np.hypot(r[:, 0] - x, r[:, 1] - y))) for r in roads)
K = "/Game/African_slums_of_Kibera/Mesh/"
items = []
def add(asset, x, y, yaw, scale=1.0, dz=0.0, label=""): items.append({"asset": asset, "x": round(x * 100), "y": round(y * 100), "z": round((z(x, y) + dz) * 100), "yaw": round(yaw, 1), "scale": scale, "label": label})

# --- Gaon (mitti ke): har gaon mein kuan ke charon taraf 3 galiyan; gali ke dono taraf ghar, har ghar ka aangan + boundary-deewar + phaatak ---
PO = {k: (v[0] / 100, v[1] / 100) for k, v in L["poi_cm"].items()}
FRONT = float(os.environ.get("KR_FRONT", "-90"))     # import ke baad mesh ka saamna +Y hai -> yaw mein -90
HAZEL = "/Game/CommonHazel/Geometry/SimpleWind/SM_CommonHazel_"
HOUSES = ["SM_Mud_House_A", "SM_Mud_House_B", "SM_Mud_House_C", "SM_Mud_House_D", "SM_Mud_House_F", "SM_Mud_Hut_Round", "SM_Mud_House_A", "SM_Mud_House_C", "SM_Mud_House_E", "SM_Mud_House_F", "SM_Mud_Hut_Round", "SM_Mud_Ruin"]
VILL = L.get("villages_cm") or [["PuranaGaon", PO["PuranaGaon"][0] * 100, PO["PuranaGaon"][1] * 100, (82 if SM < 2 else 140) * 100]]
placed = []; n = 0; counts = {}
for vi, (vname, vx_, vy_, vr_) in enumerate(VILL):
    cx, cy, vrad = vx_ / 100, vy_ / 100, vr_ / 100; tag = "" if vi == 0 else f"_{vi + 1}"; n0 = n
    def flat_ok(x, y): return abs(z(x + 5, y) - z(x - 5, y)) < 1.2 and abs(z(x, y + 5) - z(x, y - 5)) < 1.2 and math.hypot(x - cx, y - cy) < vrad - 6
    add("SM_Mud_Well", cx, cy, 20, 1.0, -0.05, "Kuan" + tag)
    add("SM_Mud_Chabutra", cx + 11, cy - 8, 0, 1.0, -0.05, "Chabutra" + tag); add(HAZEL + "Field_01", cx + 11, cy - 8, 40, 1.9, 0.35, "Ped_Chabutra" + tag)
    base = rng.uniform(0, 2 * math.pi)
    for li in range(3):
        la = base + li * 2 * math.pi / 3 + rng.uniform(-0.25, 0.25); ux, uy = math.cos(la), math.sin(la); vx, vy = -uy, ux
        for s_ in range(17, int(vrad) - 8, 15):
            for side in (-1, 1):
                off = 11.5 + rng.uniform(-1.0, 1.5); jit = rng.uniform(-2.0, 2.0)
                x, y = cx + ux * (s_ + jit) + vx * side * off, cy + uy * (s_ + jit) + vy * side * off
                if not flat_ok(x, y) or road_dist(x, y) < 8 or any(math.hypot(x - px, y - py) < 13 for px, py in placed): continue
                placed.append((x, y)); name = HOUSES[n % len(HOUSES)]; n += 1
                face = math.degrees(math.atan2(-vy * side, -vx * side)); yaw = face + FRONT + rng.uniform(-7, 7)
                add(name, x, y, yaw, 1.0, -0.2, f"Ghar_{n:03d}")
                fx, fy = math.cos(math.radians(face)), math.sin(math.radians(face)); sx, sy = -fy, fx
                def put(asset, d, sd, label, rot=None, dz=0.0, sc=1.0):
                    px, py = x + fx * d + sx * sd, y + fy * d + sy * sd; add(asset, px, py, rng.uniform(0, 360) if rot is None else rot, sc, dz, f"{label}_{n:03d}")
                wy = face + 90
                put("SM_Mud_Gate", 8.3, -1.0, "Phaatak", wy, -0.05)
                put("SM_Mud_Wall_6m", 8.3, -5.4, "DeewarA", wy + rng.uniform(-3, 3), -0.1); put("SM_Mud_Wall_6m", 8.3, 3.6, "DeewarB", wy + rng.uniform(-3, 3), -0.1)
                if n % 2 == 0: put("SM_Mud_Wall_6m", 5.2, -8.3, "DeewarC", face + rng.uniform(-4, 4), -0.1)
                if n % 3 != 0: put("SM_Mud_Wall_6m", 5.2, 6.6, "DeewarD", face + rng.uniform(-4, 4), -0.1)
                if name != "SM_Mud_Ruin":
                    if n % 2 == 0: put("SM_Mud_Charpai", 5.5, 2.8, "Charpai", yaw + rng.uniform(-30, 30))
                    if n % 3 == 0: put("SM_Mud_Matke", 4.6, -3.6, "Matke")
                    if n % 4 == 1: put("SM_Mud_Tulsi", 6.2, 0.6, "Tulsi", yaw)
                    if n % 3 == 1: put("SM_Mud_Kothi", 3.9, 4.6, "Kothi")
                    if n % 4 == 2: put("SM_Mud_Haystack", -1.5, 8.5, "Bhoosa")
                    if n % 5 == 3: put("SM_Mud_Shed", 0.0, -9.5, "PashuShala", yaw)
                if n % 2 == 1: put(HAZEL + ["Forest_02", "Field_02", "Forest_01", "Field_03"][n % 4], -6.5, rng.uniform(-4, 4), "Ped", None, -0.1, rng.uniform(1.1, 1.7))
    counts[vname] = n - n0
print("gaon:", counts)
cx, cy = PO["PuranaGaon"]
main = roads[0]
# bail-gaadi raste par, gaon ke bahar
bx, by = main[8]; d = main[9] - main[8]
out = {"village": items, "cart": {"x": round(bx * 100), "y": round(by * 100), "z": round(z(bx, by) * 100), "yaw": round(math.degrees(math.atan2(d[1], d[0])), 1)},
       "mandir": {"x": round(PO["MandirHill"][0] * 100), "y": round(PO["MandirHill"][1] * 100), "z": round(z(*PO["MandirHill"]) * 100)}, "ghat": {"x": round(PO["EscapeGhat"][0] * 100), "y": round(PO["EscapeGhat"][1] * 100), "z": round(z(*PO["EscapeGhat"]) * 100)}}
# ghat ke paas paani ki sabse nazdeeki jagah (naav ke liye)
best = None
for a in np.linspace(0, 2 * math.pi, 72):
    for r in range(5, 400, 4):
        x, y = PO["EscapeGhat"][0] + r * math.cos(a), PO["EscapeGhat"][1] + r * math.sin(a)
        if abs(x) < (HH - 4) * SM and abs(y) < (HH - 4) * SM and z(x, y) < -4.6:
            if best is None or r < best[2]: best = (x, y, r, a)
            break
out["boat"] = {"x": round(best[0] * 100), "y": round(best[1] * 100), "yaw": round(math.degrees(best[3]) + 90, 1)}
json.dump(out, open(os.path.join(ROOT, "Saved", "village.json"), "w"))
print("houses", len(placed), "items", len(items), "boat", out["boat"], "mandir z", out["mandir"]["z"], "cart", out["cart"])
