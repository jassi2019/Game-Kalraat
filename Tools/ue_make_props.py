"""Fab ke chhote saaman ki jagah (gaon mein hand-pump, kuan/mandir/ghat par laalten, purani machine, motorbike, cycle) -> Saved/props.json"""
import os, json, math, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_5km"))
h = np.load(os.path.join(SRC, "height_m.npy")); L = json.load(open(os.path.join(SRC, "Slice_1km_Layout.json"))); HH = h.shape[0] // 2; SM = float(L.get("metres_per_px", 1.0))
rng = np.random.default_rng(17)
def z(x, y): return float(h[int(round(y / SM)) + HH, int(round(x / SM)) + HH])
F = "/Game/Fab/"; out = []
def add(kind, mesh, x, y, yaw, height_m, label, light=None):
    out.append({"kind": kind, "mesh": mesh, "x": round(x * 100), "y": round(y * 100), "z": round(z(x, y) * 100), "yaw": round(yaw, 1), "height_cm": None if height_m is None else height_m * 100, "label": label, "light": light})
for vi, (vn, vx, vy, vr) in enumerate(L.get("villages_cm", [])):
    cx, cy = vx / 100, vy / 100
    add("pump", F + "Old_Rustic_Hand_Water_Pump", cx + 4.5, cy - 2.0, rng.uniform(0, 360), 1.6, f"HandPump_{vi + 1}")
    if vi == 0: add("pump", F + "Old_Rustic_Hand_Water_Pump", cx - 38, cy + 22, rng.uniform(0, 360), 1.6, f"HandPump_{vi + 1}b")
    add("lantern", F + "Old_Lantern", cx + 1.2, cy - 2.2, rng.uniform(0, 360), 0.45, f"Laalten_Kuan_{vi + 1}", (1.0, 0.55, 0.2))
    a = rng.uniform(0, 6.28); add("lantern", F + "Old_Lantern", cx + math.cos(a) * 24, cy + math.sin(a) * 24, rng.uniform(0, 360), 0.45, f"Laalten_Gali_{vi + 1}", (1.0, 0.55, 0.2))
    a = rng.uniform(0, 6.28); add("bicycle", F + "Old_Bicycle", cx + math.cos(a) * 9, cy + math.sin(a) * 9, rng.uniform(0, 360), 1.0, f"Cycle_{vi + 1}")          # har gaon mein cycle
    a = rng.uniform(0, 6.28); add("bike", F + "Game_Ready_Sidecar_Motorbike", cx + math.cos(a) * 15, cy + math.sin(a) * 15, math.degrees(a) + 90, 1.15, f"SidecarBike_{vi + 1}")   # har gaon mein sidecar bike
gx, gy = L["villages_cm"][0][1] / 100, L["villages_cm"][0][2] / 100
add("bicycle", F + "Old_Bicycle", gx + 30, gy + 26, 110, 1.0, "Cycle_1b")
add("machine", F + "Old_Machine", gx - 120, gy - 95, 30, 3.0, "PuraniMachine")          # gaon ke bahar padi jung-lagi machine
mx, my = L["poi_cm"]["MandirHill"][0] / 100, L["poi_cm"]["MandirHill"][1] / 100
for k, (dx, dy) in enumerate([(-46, 4), (-46, -4)]): add("lantern", F + "Old_Lantern", mx + dx, my + dy, 0, 0.45, f"Laalten_Mandir_{k + 1}", (1.0, 0.4, 0.12))
ex, ey = L["poi_cm"]["EscapeGhat"][0] / 100, L["poi_cm"]["EscapeGhat"][1] / 100
for k, dx in enumerate((-8, 8)): add("lantern", F + "Old_Lantern", ex + dx, ey - 30, 0, 0.45, f"Laalten_Ghat_{k + 1}", (1.0, 0.6, 0.25))
add("bike", F + "Game_Ready_Sidecar_Motorbike", ex + 14, ey - 42, 20, 1.15, "SidecarBike_Ghat")                                  # ghat par utarte hi ek bike
OW = "/Game/OldWest/VOL6/Meshes/"
for k, (dx, dy) in enumerate([(-9, 0), (-9, 1.6), (-9, -1.6), (-7.5, 2.6), (-7.5, -2.6), (-10.5, 0.8), (-10.5, -0.8)]):            # Shiv murti ke chabutre par mombattiyan
    add("candles", OW + ["SM_Candles_01a", "SM_Candles_01b", "SM_Candles_01c"][k % 3], mx + dx, my + dy, rng.uniform(0, 360), None, f"Mombatti_{k + 1}", (1.0, 0.5, 0.15) if k == 0 else None)
for vi, (vn, vx, vy, vr) in enumerate(L.get("villages_cm", [])):                                                                        # kheti ke auzaar
    for k in range(3): a = rng.uniform(0, 6.28); add("tool", OW + "SM_Farm_Tool_01" + "abc"[k], vx / 100 + math.cos(a) * 20, vy / 100 + math.sin(a) * 20, rng.uniform(0, 360), None, f"Auzaar_{vi + 1}_{k + 1}")
json.dump(out, open(os.path.join(ROOT, "Saved", "props.json"), "w")); print("props", len(out))
