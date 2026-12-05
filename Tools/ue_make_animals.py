"""Janwaron ki jagah nikalta hai (jungle / maidan / daldal ke hisaab se) -> Saved/animals.json"""
import os, json, numpy as np
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_5km"))
h = np.load(os.path.join(SRC, "height_m.npy")); HH = h.shape[0] // 2; L = json.load(open(os.path.join(SRC, "Slice_1km_Layout.json")))
W = {n: np.asarray(Image.open(os.path.join(SRC, "Layers", f"Slice_1km_{n}.png")).convert("L")).astype(np.float32) / 255 for n in ["Grass", "Forest", "Swamp", "Riverbank", "Dirt", "Mud", "Rock"]}
gy, gx = np.gradient(h); slope = np.hypot(gx, gy) / float(L.get("metres_per_px", 1.0)); rng = np.random.default_rng(5)
PO = {k: (v[0] / 100, v[1] / 100) for k, v in L["poi_cm"].items()}
SM = float(L.get("metres_per_px", 1.0)); ys, xs = np.mgrid[-HH:HH + 1, -HH:HH + 1] * SM      # metres
far = lambda k, r: np.hypot(xs - PO[k][0], ys - PO[k][1]) > r
flat = (slope < 0.25) & (h > -3.0)
HAB = {"forest": (W["Forest"] > 0.45) & flat & far("PuranaGaon", 200), "grass": (W["Grass"] > 0.45) & flat & far("PuranaGaon", 200) & (h < 60),
       "shore": (h > -4.3) & (h < -3.3) & (W["Riverbank"] > 0.3) & (np.hypot(xs - PO["PuranaGaon"][0], ys - PO["PuranaGaon"][1]) < 1500), "swamp": (h > -4.2) & (h < -2.8) & (W["Riverbank"] > 0.3) & (np.hypot(xs - PO["PuranaGaon"][0], ys - PO["PuranaGaon"][1]) < 1500),
       "village": (np.hypot(xs - PO["PuranaGaon"][0], ys - PO["PuranaGaon"][1]) < 70) & flat,
       "daldal_kinara": (W["Swamp"] > 0.08) & (W["Swamp"] < 0.5) & (h > -3.6) & (slope < 0.4),
       "mandir": (np.hypot(xs - PO["MandirHill"][0], ys - PO["MandirHill"][1]) < 40) & (np.hypot(xs - PO["MandirHill"][0], ys - PO["MandirHill"][1]) > 9) & flat,
       "daldal": (W["Swamp"] > 0.25) & (h > -3.9) & (slope < 0.4),
       "gaon_sab": np.any([np.hypot(xs - v[1] / 100, ys - v[2] / 100) < v[3] / 100 - 10 for v in L.get("villages_cm", [])], axis=0) & flat if L.get("villages_cm") else flat & False,
       "ghat": (np.hypot(xs - PO["EscapeGhat"][0], ys - PO["EscapeGhat"][1]) < 260) & (np.hypot(xs - PO["EscapeGhat"][0], ys - PO["EscapeGhat"][1]) > 25) & flat & (h > -2.5),
       "raasta": (W["Dirt"] > 0.3) & flat & (np.hypot(xs - PO["EscapeGhat"][0], ys - PO["EscapeGhat"][1]) < 900),
       "khet": (W["Mud"] > 0.5) & (np.hypot(xs - PO["PuranaGaon"][0], ys - PO["PuranaGaon"][1]) < 330) & (h > 0)}
A, F = "/Game/AnimalVarietyPack/", "/Game/AfricanAnimalsPack/"
SPEC = [  # name, mesh, idle anim, habitat, count, min distance between, scale
 ("Hiran_Maada", A + "DeerStagAndDoe/Meshes/SK_DeerDoe", "ANIM_DeerDoe_IdleBreathe", "forest", 14, 25, 1.0), ("Hiran_Nar", A + "DeerStagAndDoe/Meshes/SK_DeerStag", "ANIM_DeerStag_IdleBreathe", "forest", 6, 60, 1.0),
 ("Lomdi", A + "Fox/Meshes/SK_Fox", "ANIM_Fox_IdleAggressive", "forest", 6, 70, 1.0), ("Suar", A + "Pig/Meshes/SK_Pig", "ANIM_Pig_IdleBreathe", "forest", 8, 40, 0.8),
 ("Bhediya", A + "Wolf/Meshes/SK_Wolf", "ANIM_Wolf_IdleAggressive", "forest", 6, 50, 1.0), ("Kauwa", A + "Crow/Meshes/SK_Crow", "ANIM_Crow_IdleLookAround", "village", 12, 8, 1.0), ("Kauwa_Mandir", A + "Crow/Meshes/SK_Crow", "ANIM_Crow_IdleLookAround", "mandir", 10, 5, 1.0), ("Kauwa_Daldal", A + "Crow/Meshes/SK_Crow", "ANIM_Crow_IdleLookAround", "daldal", 14, 12, 1.0), ("Kauwa_Gaon2", A + "Crow/Meshes/SK_Crow", "ANIM_Crow_IdleLookAround", "gaon_sab", 24, 10, 1.0),
 ("Magarmach", F + "Crocodile/Meshes/SK_Crocodile", "ANIM_Crocodile_Idle", "shore", 6, 18, 0.8), ("DariyaiGhoda", F + "Hippopotamus/Meshes/SK_Hippopotamus", "ANIM_Hippopotamus_IdleBreathe", "swamp", 3, 25, 1.0),
 ("Haathi", F + "Elephant/Meshes/SK_Elephant", "ANIM_Elephant_IdleBreathe", "grass", 3, 60, 1.0), ("Zebra", F + "Zebra/Meshes/SK_Zebra", "ANIM_Zebra_IdleBreathe", "grass", 6, 20, 1.0),
 ("Gainda", F + "Rhinoceros/Meshes/SK_Rhinoceros", "ANIM_Rhinoceros_IdleBreathe", "grass", 2, 80, 1.0), ("Sher", F + "LionAndLioness/Meshes/SK_Lion_LOD0", "ANIM_Lion_IdleBreathe", "grass", 2, 90, 1.0),
 ("Sherni", F + "LionAndLioness/Meshes/SK_Lioness_LOD0", "ANIM_Lion_IdleBreathe", "grass", 3, 40, 1.0),
 ("Kauwa_Ghat", A + "Crow/Meshes/SK_Crow", "ANIM_Crow_IdleLookAround", "ghat", 10, 6, 1.0), ("Hiran_Ghat", A + "DeerStagAndDoe/Meshes/SK_DeerDoe", "ANIM_DeerDoe_IdleBreathe", "ghat", 4, 25, 1.0),
 ("Suar_Raasta", A + "Pig/Meshes/SK_Pig", "ANIM_Pig_IdleBreathe", "raasta", 4, 40, 0.8), ("Bhediya_Raasta", A + "Wolf/Meshes/SK_Wolf", "ANIM_Wolf_IdleAggressive", "raasta", 3, 60, 1.0),
 ("Lakadbaggha", "Hyenas_A3_AllMotion", "Hyenas_A3_AllMotionHyenas_A15_Idle", "daldal_kinara", 9, 30, 0.6), ("Bandar", "Monkey_B1", "Monkey_B1_Anim", "mandir", 8, 7, 1.0), ("Bhains", "Buffalo_A11", "Buffalo_A1_Anim", "khet", 6, 14, 0.85)]
out = []; taken = []
for name, mesh, anim, hab, count, mind, sc in SPEC:
    iy, ix = np.nonzero(HAB[hab]); got = []
    if len(ix) == 0: print("NO HABITAT", name, hab); continue
    for k in rng.permutation(len(ix))[:6000]:
        x, y = (int(ix[k]) - HH) * SM, (int(iy[k]) - HH) * SM
        if all(np.hypot(x - a, y - b) > mind for a, b in got) and all(np.hypot(x - a, y - b) > 6 for a, b in taken):
            got.append((x, y)); taken.append((x, y))
            out.append({"label": f"{name}_{len(got):02d}", "mesh": mesh, "anim": anim, "x": round(x * 100), "y": round(y * 100), "z": round(float(h[int(iy[k]), int(ix[k])]) * 100), "yaw": round(float(rng.uniform(0, 360)), 1), "scale": sc})
            if len(got) >= count: break
    print(f"{name:14s} {len(got)}/{count}  ({hab}, {len(ix)} m2)")
json.dump(out, open(os.path.join(ROOT, "Saved", "animals.json"), "w")); print("total", len(out))
