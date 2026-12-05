"""Layer masks + height se pathar/jhaadi/fern/ghaas ki jagah (positions) nikalta hai -> Saved/scatter.json
Run: python Tools/ue_make_scatter.py   phir editor mein Tools/ue_apply_scatter.py (bridge se)
"""
import os, json, numpy as np
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_5km"))
N = int(np.load(os.path.join(SRC, "height_m.npy"), mmap_mode="r").shape[0]); H = N // 2
h = np.load(os.path.join(SRC, "height_m.npy")).astype(np.float32)
W = {n: np.asarray(Image.open(os.path.join(SRC, "Layers", f"Slice_1km_{n}.png")).convert("L")).astype(np.float32) / 255 for n in
     ["Grass", "Forest", "Mud", "Rock", "Riverbank", "Dirt", "Swamp"]}
gy, gx = np.gradient(h); slope = np.hypot(gx, gy)
rng = np.random.default_rng(7)
P = "/Game/Environment/PolyHaven/"
def mp(pack, name): return f"{P}{pack}/{pack}/StaticMeshes/{name}"

def sample(density, count_hint):
    """density: (N,N) array instances per m2. Rejection-sample continuous positions."""
    density = density * SM * SM * KD                 # prati m2 -> prati pixel
    dmax = float(density.max()); out = []
    if dmax <= 0: return np.zeros((0, 2))
    tries = int(N * N * dmax * 1.05) + 10
    x = rng.uniform(0, N - 1.001, tries); y = rng.uniform(0, N - 1.001, tries)
    keep = rng.uniform(0, dmax, tries) < density[y.astype(int), x.astype(int)]
    return np.stack([x[keep], y[keep]], 1)

def height_at(p):
    x0 = p[:, 0].astype(int); y0 = p[:, 1].astype(int); fx = p[:, 0] - x0; fy = p[:, 1] - y0
    return (h[y0, x0] * (1 - fx) * (1 - fy) + h[y0, x0 + 1] * fx * (1 - fy) + h[y0 + 1, x0] * (1 - fx) * fy + h[y0 + 1, x0 + 1] * fx * fy)

dry = (h > -3.3).astype(np.float32)                       # paani ke upar
open_ = np.clip(1 - 2.5 * (W["Dirt"] + W["Mud"]), 0, 1)   # raste / khet / gaon ka aangan khali
ys, xs = np.mgrid[0:N, 0:N]
_L = json.load(open(os.path.join(SRC, "Slice_1km_Layout.json"))); SM = float(_L.get("metres_per_px", 1.0))      # 1 px kitne metre
KD = float(os.environ.get("KR_DENSITY", "1.0" if SM < 2 else "0.18"))      # laptop ke liye halka (lag fix)                                             # bade map par ghanapan kam
XM, YM = (xs - H) * SM, (ys - H) * SM
def away(cx, cy, r): return np.clip((np.hypot(XM - cx, YM - cy) - r) / 15, 0, 1)
_poi = {k: (v[0] / 100, v[1] / 100) for k, v in json.load(open(os.path.join(SRC, "Slice_1km_Layout.json")))["poi_cm"].items()}
clear = away(*_poi["MandirHill"], 60) * away(*_poi["EscapeGhat"], 30)
for _v in (_L.get("villages_cm") or [["PuranaGaon", _poi["PuranaGaon"][0] * 100, _poi["PuranaGaon"][1] * 100, 6200]]): clear = clear * away(_v[1] / 100, _v[2] / 100, _v[3] / 100 + 8)   # gaon, mandir, ghat ke beech jagah
if "Jharna" in _poi: clear = clear * away(*_poi["Jharna"], 36)
# nadi ke paani mein kuch na uge
if "Jharna2" in _poi: clear = clear * away(*_poi["Jharna2"], 36)
for _riv in (_L.get("rivers_cm") or ([_L["river_cm"]] if _L.get("river_cm") else [])):
    _d = np.full((N, N), 1e9, np.float32); _pts = [(p[0] / 100, p[1] / 100) for p in _riv]
    for _i, ((x0, y0), (x1, y1)) in enumerate(zip(_pts[:-1], _pts[1:])):
        vx, vy = x1 - x0, y1 - y0; t = np.clip(((XM - x0) * vx + (YM - y0) * vy) / (vx * vx + vy * vy + 1e-6), 0, 1)
        _d = np.minimum(_d, np.hypot(XM - (x0 + t * vx), YM - (y0 + t * vy)) - (8 + 12 * _i / len(_pts)))
    clear = clear * np.clip((_d - 2.5) / 6, 0, 1)

# --- jahan khiladi jata hai (gaon, raste, nadi, jharne, mandir, ghat) wahan jungle ghana, door ke ilaake halke ---
FOC = np.ones((N, N), np.float32)
if SM >= 2:
    foc = np.zeros((N, N), np.float32)
    def _pl(pts, reach):
        d = np.full((N, N), 1e9, np.float32)
        for (x0, y0), (x1, y1) in zip(pts[:-1], pts[1:]):
            vx, vy = x1 - x0, y1 - y0; t = np.clip(((XM - x0) * vx + (YM - y0) * vy) / (vx * vx + vy * vy + 1e-6), 0, 1); d = np.minimum(d, np.hypot(XM - (x0 + t * vx), YM - (y0 + t * vy)))
        return np.clip(1 - d / reach, 0, 1)
    for _v in _L.get("villages_cm", []): foc = np.maximum(foc, np.clip(1 - (np.hypot(XM - _v[1] / 100, YM - _v[2] / 100) - _v[3] / 100) / 550, 0, 1))
    for _r in _L.get("roads_cm", {}).values(): foc = np.maximum(foc, _pl([(p[0] / 100, p[1] / 100) for p in _r[::3]], 170))
    for _r in _L.get("rivers_cm", []): foc = np.maximum(foc, _pl([(p[0] / 100, p[1] / 100) for p in _r[::6]], 230))
    for _k in ("MandirHill", "EscapeGhat", "Jharna", "Jharna2"):
        if _k in _poi: foc = np.maximum(foc, np.clip(1 - np.hypot(XM - _poi[_k][0], YM - _poi[_k][1]) / 520, 0, 1))
    FOC = (0.16 + 3.0 * foc ** 1.3).astype(np.float32)
    print("focus area km2", round(float((foc > 0.3).sum()) * SM * SM / 1e6, 2))
SPECS = [  # name, meshes, density map, scale range, sink cm, cull (cm), collide
    ("rocks_big", [mp("rock_moss_set_01", f"rock_moss_set_01_rock0{i}") for i in range(1, 7)],
        (0.006 * W["Rock"] + 0.0012 * W["Riverbank"] + 0.0006 * W["Forest"] + 0.00012 * W["Grass"]) * dry * clear, (0.6, 1.6), 25, 30000, True),
    ("rocks_mid", [mp("rock_moss_set_02", f"rock_moss_set_02_rock{i:02d}") for i in range(7, 14)],
        (0.008 * W["Rock"] + 0.004 * W["Riverbank"] + 0.0012 * W["Forest"] + 0.0003 * W["Grass"]) * dry * clear, (0.5, 1.3), 12, 12000, True),
    ("boulders", [mp("boulder_01", "boulder_01")],
        (0.002 * W["Rock"] + 0.0004 * W["Forest"]) * dry * clear, (1.2, 2.6), 30, 30000, True),
    ("crags", [mp("rock_moss_set_01", f"rock_moss_set_01_rock0{i}") for i in range(1, 7)] + [mp("boulder_01", "boulder_01")],        # pahad ki dhalaan par badi chattanen
        0.0055 * W["Rock"] * (h > 60) * dry, (5.0, 14.0), 180, 70000, True),
    ("shrubs", [mp("shrub_02", f"shrub_02_{c}") for c in "abcd"],
        (0.012 * W["Forest"] + 0.0025 * W["Grass"] + 0.006 * W["Swamp"]) * dry * open_ * clear, (0.9, 1.9), 6, 9000, False),
    ("ferns", [mp("fern_02", f"fern_02_{c}") for c in "abcd"],
        (0.014 * W["Forest"] + 0.006 * W["Swamp"] + 0.0005 * W["Grass"]) * dry * open_ * clear, (1.0, 2.0), 3, 3500, False),
    ("trees_big", [f"/Game/CommonHazel/Geometry/SimpleWind/SM_CommonHazel_Field_0{i}" for i in (1, 2, 3)],
        (0.0048 * W["Forest"] + 0.0010 * W["Grass"] + 0.002 * W["Swamp"]) * dry * open_ * clear, (1.3, 2.1), 10, 32000, True),
    ("trees_forest", [f"/Game/CommonHazel/Geometry/SimpleWind/SM_CommonHazel_Forest_0{i}" for i in (1, 2, 3, 4)],
        (0.011 * W["Forest"] + 0.0020 * W["Grass"] + 0.004 * W["Swamp"] + 0.001 * W["Riverbank"]) * dry * open_ * clear, (1.2, 2.2), 10, 24000, True),
    ("saplings", [f"/Game/CommonHazel/Geometry/SimpleWind/SM_CommonHazel_Sapling_0{i}" for i in (1, 2, 3, 4)],
        (0.007 * W["Forest"] + 0.002 * W["Grass"] + 0.003 * W["Swamp"]) * dry * open_ * clear, (0.9, 1.6), 5, 7000, False),
    ("seedlings", [f"/Game/CommonHazel/Geometry/SimpleWind/SM_CommonHazel_Seedling_0{i}" for i in (1, 2, 3, 4)],
        (0.015 * W["Forest"] + 0.003 * W["Grass"] + 0.005 * W["Swamp"]) * dry * open_ * clear, (0.9, 1.6), 3, 3000, False),
    ("berries", [f"/Game/PN_WildBerries/Meshes/Blackberry/Blackberry_0{i}" for i in (1, 2, 3, 4, 7, 8)] + [f"/Game/PN_WildBerries/Meshes/Blueberry/Blueberry_0{i}" for i in (1, 2, 3, 4, 5, 8)],
        (0.011 * W["Forest"] + 0.004 * W["Grass"] + 0.006 * W["Swamp"] + 0.002 * W["Riverbank"]) * dry * open_ * clear, (0.9, 1.5), 3, 3500, False),
    ("grass_clump", [mp("grass_medium_02", f"grass_medium_02_{c}") for c in "cde"],
        (0.020 * W["Grass"] + 0.010 * W["Forest"]) * dry * open_ * clear, (1.8, 3.2), 3, 3500, False),
    ("stumps", [mp("tree_stump_01", "tree_stump_01"), mp("dead_tree_trunk_02", "dead_tree_trunk_02")],
        (0.0007 * W["Forest"] + 0.0004 * W["Swamp"]) * dry * clear, (0.8, 1.3), 8, 9000, True),
]
out = {"groups": []}; total = 0
for name, meshes, dens, (s0, s1), sink, cull, collide in SPECS:
    plant = not collide or name.startswith("trees")
    p = sample(dens * (FOC if plant else 1.0) * (1.0 if (SM < 2 or collide or name.startswith("trees")) else 0.5), 0); z = height_at(p)      # jungle ke neeche jhaadiyan/fern (laptop ke hisaab se)       # bade map par chhote paudhe aur kam
    idx = rng.integers(0, len(meshes), len(p)); yaw = rng.uniform(0, 360, len(p)); sc = rng.uniform(s0, s1, len(p))
    for mi, m in enumerate(meshes):
        k = idx == mi
        inst = np.stack([(p[k, 0] - H) * 100 * SM, (p[k, 1] - H) * 100 * SM, z[k] * 100 - sink * sc[k], yaw[k], sc[k]], 1)
        out["groups"].append({"group": name, "mesh": m, "cull": cull, "collide": collide, "inst": np.round(inst, 1).tolist()})
    total += len(p); print(f"{name:12s} {len(p):6d}")
json.dump(out, open(os.path.join(ROOT, "Saved", "scatter.json"), "w"))
print("total", total)
