"""ANDHERA DWEEP - 5 km x 5 km island.  Beech mein bahut ooncha chattani pahad (barf nahi), uski dakshin dhalaan se DO jharne
(baayein + daayein), dono nadiyan dakshin mein samundar tak. Daldal nahi.
1513 px heightmap, 1 px = 3.3 m  (Unreal: landscape scale XY = 330, Z = 400 -> 1 unit = 1/32 m, +-1024 m).
Run: python make_island5.py <output_folder>
"""
import sys, json, numpy as np
from PIL import Image
OUT = sys.argv[1]
N = 1513; H = N // 2; S = 3.3; ZS = 400.0; ZU = 128.0 * 100.0 / ZS        # ZU = units per metre (32)
ys, xs = (np.mgrid[-H:H+1, -H:H+1] * S).astype(np.float32)                 # metres
I = lambda m: int(round(m / S)) + H
def fbm(cells, octaves, seed):
    r = np.random.default_rng(seed); acc = np.zeros((N, N), np.float32); amp = 1; tot = 0
    for o in range(octaves):
        c = cells * 2 ** o; s = r.random((c + 1, c + 1)).astype(np.float32)
        acc += amp * np.asarray(Image.fromarray(s).resize((N, N), Image.BICUBIC)); tot += amp; amp *= 0.5
    return acc / tot - 0.5
def smooth(a, b, t): t = np.clip((t - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def dist_to_polyline(pts):
    d = np.full((N, N), 1e9, np.float32); tt = np.zeros((N, N), np.float32); n = len(pts) - 1
    for i, ((x0, y0), (x1, y1)) in enumerate(zip(pts[:-1], pts[1:])):
        vx, vy = x1 - x0, y1 - y0; L2 = vx * vx + vy * vy + 1e-6
        t = np.clip(((xs - x0) * vx + (ys - y0) * vy) / L2, 0, 1)
        dd = np.hypot(xs - (x0 + t * vx), ys - (y0 + t * vy)); c = dd < d
        d = np.where(c, dd, d); tt = np.where(c, (i + t) / n, tt)
    return d, tt
def catmull(pts, n=14):
    p = [np.array(q, np.float32) for q in pts]; out = []
    for i in range(len(p) - 1):
        a, b, c, d = p[max(i - 1, 0)], p[i], p[i + 1], p[min(i + 2, len(p) - 1)]
        for t in np.linspace(0, 1, n, endpoint=False): out.append(0.5 * (2 * b + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (-a + 3 * b - 3 * c + d) * t ** 3))
    out.append(p[-1]); return [tuple(float(v) for v in q) for q in out]
def blur(a, r):
    k = np.arange(-int(3 * r), int(3 * r) + 1); g = np.exp(-k ** 2 / (2 * r * r)); g /= g.sum(); pad = len(k) // 2; b = np.pad(a, pad, mode='edge').astype(np.float32)
    b = sum(g[i] * b[:, i:i + a.shape[1]] for i in range(len(k))); return sum(g[i] * b[i:i + a.shape[0], :] for i in range(len(k)))

WATER = -4.0; POOL = 8.0
PEAK = (0, -150)
JH = [(-1060, -60), (1060, -230)]                   # do jharnon ke kund: pahad ke PASCHIM aur POORAB mein (nadi pahad ke beech/choti se nikal kar dono taraf jati hai)
SRC = [(-90, -160), (90, -150)]                     # dono dharaon ka udgam: choti ke paas
VILLAGES = [('PuranaGaon', 0, 1380, 150), ('PaschimGaon', -1350, 820, 105), ('PoorabGaon', 1250, 1150, 105), ('UttarGaon', -350, -1720, 100)]   # naam, x, y, maidan ka radius
POI = {'MandirHill': (1500, 420), 'EscapeGhat': (40, 2060), 'Jharna': JH[0], 'Jharna2': JH[1], 'Pahad': PEAK}
for (vn, vx, vy, vr) in VILLAGES: POI[vn] = (vx, vy)
# --- island: tedha-medha kinara
r = np.hypot(xs, ys * 1.03)
coast = 2120 + 330 * fbm(3, 4, 21) * 2 + 90 * fbm(9, 3, 22) * 2
inland = coast - r
h = -22 + 16 * smooth(-420, -20, inland) + 6.2 * smooth(-25, 70, inland) + 7.0 * smooth(50, 420, inland)
h += (6 * fbm(5, 4, 1) * 2 + 9 * fbm(8, 3, 11) * 2 + 14 * fbm(3, 3, 12) * 2) * smooth(60, 300, inland)
# --- Everest jaisa pahad: 820 m, nukeela, khadi chattanen (barf nahi)
dp = np.hypot((xs - PEAK[0]) * 0.92, ys - PEAK[1])
core = (1 - smooth(40, 1550, dp)) ** 1.75
theta = np.arctan2(ys - PEAK[1], xs - PEAK[0]); warp = fbm(3, 4, 41) * 2
spurs = (0.5 + 0.5 * np.sin(5 * theta + warp * 5.0)) ** 1.5
rd = lambda c, o, sd: np.clip(1 - np.abs(fbm(c, o, sd) * 2), 0, 1)
r1 = rd(4, 6, 31) ** 1.5; r2 = rd(10, 5, 33) ** 1.3; r3 = rd(26, 4, 35)
shape = 0.40 + 0.36 * r1 + 0.14 * spurs * (1 - core * 0.6) + 0.18 * r2
# Everest jaisi bagal ki chotiyan (Lhotse/Nuptse jaisi): unka 'core' mukhya pahad ke core mein milta hai, taaki un par bhi wahi chattani banavat aaye
SUBS = [(-470, -430, 0.70, 520), (430, -520, 0.74, 540), (90, -840, 0.60, 470), (-320, 140, 0.48, 420), (380, 80, 0.45, 400)]
cc = core.copy()
for (px_, py_, k_, pr_) in SUBS:
    d_ = np.hypot((xs - px_) * (1 + 0.25 * warp), ys - py_); cc = np.maximum(cc, k_ * np.clip(1 - d_ / pr_, 0, 1) ** 1.3)
core = cc
mount = 760 * core * shape + 150 * np.exp(-(dp / 200.0) ** 2) + 46 * r3 * np.sqrt(core) * smooth(0.02, 0.3, core)
# gehri ghaatiyan: choti se neeche 6 tedhi naaliyan
for k in range(6):
    ang = 2 * np.pi * k / 6 + 0.45; L_ = np.array([[PEAK[0] + np.cos(ang + 0.25 * np.sin(t * 3)) * t * 1400, PEAK[1] + np.sin(ang + 0.25 * np.sin(t * 3)) * t * 1400] for t in np.linspace(0.12, 1.0, 12)])
    dv, tv = dist_to_polyline([tuple(q) for q in L_]); mount = mount - 85 * (1 - smooth(12, 120, dv)) * np.clip(1 - tv * 0.7, 0, 1) * smooth(0.05, 0.25, core)
stepf = 34.0 + 46.0 * (fbm(5, 3, 47) + 0.5)                                                # har jagah alag seedhi ki oonchai (34-80 m)
q = (mount + 380 * fbm(9, 4, 43) * 2) / stepf; fr = q - np.floor(q)                         # zor se mudi hui (warp) - seedhi lakeerein na banein
sharp = 0.30 + 0.25 * (fbm(7, 2, 49) + 0.5)
cliff = (smooth(0.5 - sharp * 0.5, 0.5 + sharp * 0.5, fr) - fr) * stepf
patch = smooth(0.42, 0.62, fbm(6, 3, 51) + 0.5)                                             # sirf kuch hisson mein chattani deewar, baaki jagah tooti dhalaan
mount = mount + 0.34 * cliff * smooth(40, 120, mount) * patch * (0.3 + 0.7 * r2)
mount = np.nan_to_num(mount - 30 * (1 - r2) ** 2 * core * smooth(0.05, 0.4, core))
h = h + np.maximum(mount, 0) * smooth(40, 300, inland)
# --- Mandir Hill (60 m, upar 110 m chaudi samtal jagah)
mx, my = POI['MandirHill']; dm = np.hypot(xs - mx, ys - my); MZ = 60.0
h = np.where(dm < 330, np.maximum(h, MZ * (1 - smooth(60, 330, dm)) ** 0.85), h); h = np.where(dm < 62, MZ, h)
# --- do kund + do nadiyan (dono dakshin ki taraf)
rivers = [catmull([(JH[0][0] - 8, JH[0][1] + 4), (-1300, 30), (-1560, -60), (-1820, 40), (-2080, -30), (-2320, 30), (-2480, 0)]),      # paschim ki nadi -> samundar
          catmull([(JH[1][0] + 8, JH[1][1] + 4), (1300, -150), (1560, -250), (1820, -160), (2080, -250), (2320, -200), (2480, -230)])]   # poorab ki nadi -> samundar
streams = [catmull([SRC[0], (-320, -200), (-560, -120), (-800, -100), (JH[0][0] + 62, JH[0][1] - 2)]),                                 # choti se paschim ki dhara (jharne ke upar tak)
           catmull([SRC[1], (320, -110), (560, -200), (800, -210), (JH[1][0] - 62, JH[1][1] + 2)])]
dj = np.minimum(np.hypot(xs - JH[0][0], ys - JH[0][1]), np.hypot(xs - JH[1][0], ys - JH[1][1]))
f = smooth(34, 56, dj); h = h * f + (POOL - 2.2 * (1 - smooth(0, 34, dj))) * (1 - f)
dr = np.full((N, N), 1e9, np.float32); width = np.zeros((N, N), np.float32)
for rp in rivers:
    d, t = dist_to_polyline(rp); w = 12 + 12 * t + 3 * (fbm(6, 2, 5) + 0.5)
    bed = (POOL - 1.5) * (1 - t) ** 1.5 + (WATER - 3.0) * (1 - (1 - t) ** 1.5)
    bank = smooth(w, w + 45, d); carve = np.minimum(h, bed + 7.0 * smooth(0, 1, (d - w) / 45.0))
    h = np.where(dj < 40, h, h * bank + carve * (1 - bank)); h = np.where((d < w) & (dj >= 40), np.minimum(h, bed), h)
    closer = d < dr; dr = np.where(closer, d, dr); width = np.where(closer, w, width)
for sp_ in streams:                                                         # pahad par dhara ki naali (halki kataan)
    d, t = dist_to_polyline(sp_); g = (1 - smooth(4, 26, d)) * (dj > 50)
    h = h - 7.0 * g
# --- Gaon: char gaon, har ek ka samtal maidan
dg = np.full((N, N), 1e9, np.float32)
for (vn, vx, vy, vr) in VILLAGES:
    d = np.hypot(xs - vx, ys - vy); lvl = max(4.0, float(np.median(h[(d < vr)])) if (d < vr).any() else 5.0); lvl = min(lvl, 30.0)
    f = smooth(vr, vr + 90, d); h = h * f + (lvl + 0.3 * fbm(32, 2, 6)) * (1 - f); dg = np.minimum(dg, d - vr + 150)
gx, gy = POI['PuranaGaon']
# --- Jahaz ka ghat (dakshin kinara)
ex, ey = POI['EscapeGhat']; de = np.hypot(xs - ex, ys - ey)
f = smooth(70, 150, de); ghat = np.clip(-0.8 - np.clip(ys - ey, 0, 150) * 0.05, WATER - 3.0, -0.8); h = h * f + ghat * (1 - f)
# --- Daldal: jungle ke beech mein char jagah (nichli, keechad wali zameen, chhote paani ke gaddhe)
SWAMPS = [(-900, 1680, 150, 1.5), (1480, -1230, 140, 1.4), (640, 1820, 120, 1.6), (-1150, -1620, 130, 1.3), (-1750, -700, 120, 1.3)]     # x, y, radius, lambai
sw = np.zeros((N, N), np.float32)
for (sx_, sy_, sr_, se_) in SWAMPS:
    ds = np.hypot((xs - sx_) / se_, ys - sy_)
    sw = np.maximum(sw, (1 - smooth(sr_ * 0.45, sr_, ds)) * smooth(20, 120, inland) * (dp > 1300) * (dg > 260) * (dr > width + 40))
h = h * (1 - sw) + (WATER + 0.35 + 1.0 * fbm(40, 2, 12) * 2) * sw
# --- Khet
fields = np.zeros((N, N), np.float32)
FIELDS = []
for (vn, vx, vy, vr) in VILLAGES:
    for k, (ox, oy, fw, fh_, ang) in enumerate([(vr + 110, -60, 110, 70, 0.2), (-vr - 110, 30, 100, 70, -0.15), (vr + 90, 150, 90, 80, 0.05), (-vr - 90, 190, 110, 60, 0.35), (40, -vr - 110, 100, 70, 0.4)]):
        if vn == 'PuranaGaon' or k < 3: FIELDS.append((vx + ox, vy + oy, fw, fh_, ang))
for (fx, fy, fw, fh_, ang) in FIELDS:
    if float(h[I(fy), I(fx)]) < 1.0 or float(dr[I(fy), I(fx)]) < 60: continue
    ca, sa = np.cos(ang), np.sin(ang); lx = (xs - fx) * ca + (ys - fy) * sa; ly = -(xs - fx) * sa + (ys - fy) * ca
    inside = ((np.abs(lx) < fw / 2) & (np.abs(ly) < fh_ / 2)).astype(np.float32); lvl = float(h[I(fy), I(fx)])
    h = h * (1 - inside) + (lvl - 0.2) * inside; fields = np.maximum(fields, inside)
# --- Raste
V = {vn: (vx, vy) for (vn, vx, vy, vr) in VILLAGES}
roads = {'Road_Gaon_Ghat': ([(gx, gy), (30, 1600), (-20, 1820), (30, 1960), (ex, ey - 20)], 6.0),
         'Road_Gaon_Paschim': ([(gx, gy), (-380, 1250), (-760, 1080), (-1080, 930), V['PaschimGaon']], 5.0),
         'Road_Gaon_Poorab': ([(gx, gy), (360, 1330), (720, 1260), (1000, 1200), V['PoorabGaon']], 5.0),
         'Road_Poorab_Mandir': ([V['PoorabGaon'], (1330, 900), (1400, 700), (1440, 560), (mx - 20, my + 62)], 5.0),
         'Road_Paschim_Jharna': ([V['PaschimGaon'], (-1380, 520), (-1300, 300), (-1200, 150), (JH[0][0] - 30, JH[0][1] + 80)], 4.5),
         'Road_Mandir_Jharna': ([(mx - 40, my - 50), (1380, 200), (1260, 20), (1160, -90), (JH[1][0] + 30, JH[1][1] + 80)], 4.5),
         'Road_Paschim_Uttar': ([(-1300, 300), (-1480, -500), (-1300, -1050), (-900, -1500), V['UttarGaon']], 4.5)}
road_mask = np.zeros((N, N), np.float32); road_json = {}
vcol = np.zeros((N, N), np.float32)
for name, (pts, half) in roads.items():
    sp = catmull(pts, 12); d, _ = dist_to_polyline(sp)
    m = (1 - smooth(half, half + 14, d)) * (dr > width + 6); road_mask = np.maximum(road_mask, 1 - smooth(half * 0.8, half + 4, d))
    h = h * (1 - m) + (blur(h, 4) - 0.2) * m; road_json[name] = [[round(x * 100), round(y * 100)] for x, y in sp]
h = np.where(dm < 62, MZ, h); h = blur(h, 0.9)
# --- export
v = np.clip(32768 + h * ZU, 0, 65535).astype(np.uint16)
Image.fromarray(v).save(f"{OUT}/Slice_1km_Height_1009.png"); np.save(f"{OUT}/height_m.npy", h.astype(np.float32))
gyy, gxx = np.gradient(h); slope = np.degrees(np.arctan(np.hypot(gxx, gyy) / S)); land = smooth(WATER - 0.2, WATER + 2.5, h)
W = {}
W['Rock'] = smooth(22, 34, slope) * 1.3 + smooth(170, 330, h) * 1.4 + (dm < 64) * 0.8 + (1 - smooth(30, 70, dj)) * 2.5 * (h > POOL + 2)
W['Riverbank'] = (1 - smooth(WATER + 1.2, WATER + 4.5, h)) * 1.6 + (1 - smooth(width + 2, width + 22, dr)) * (1 - smooth(27, 40, slope)) * 0.8 * (dj > 70)
W['Mud'] = (1 - smooth(width + 15, width + 45, dr)) * 0.4 * (fbm(20, 3, 7) + 0.6) * land + fields * 1.2
W['Swamp'] = sw * 1.4
W['Dirt'] = road_mask * land + (1 - smooth(120, 200, dg)) * 0.7 * (fbm(24, 3, 8) + 0.7) + (1 - smooth(60, 110, de)) * 0.3
jungle = np.clip(fbm(10, 3, 13) * 2.0 + 0.8, 0, 1)
W['Forest'] = 1.4 * jungle * land * (1 - sw * 0.6) * smooth(30, 120, inland) * (1 - fields) * (1 - road_mask) * smooth(170, 250, dg) * smooth(80, 130, de) * (1 - smooth(150, 300, h) * 0.95) * (1 - smooth(22, 34, slope) * 0.8) * (dm > 75)
W['Grass'] = np.full((N, N), 0.28, np.float32) * land
tot = sum(np.clip(a, 0, None) for a in W.values()) + 1e-6
for k, a in W.items(): Image.fromarray((np.clip(a, 0, None) / tot * 255).astype(np.uint8)).save(f"{OUT}/Layers/Slice_1km_{k}.png")
def zz(x, y): return float(h[I(y), I(x)])
jh = []
for (jx, jy) in JH:
    side = 1 if jx < 0 else -1; top = max(zz(jx + side * d, jy) for d in range(45, 80, 5)); jh.append({'side': side, 'x': jx * 100, 'y': jy * 100, 'pool_cm': (POOL - 0.6) * 100, 'top_cm': round(top * 100)})
meta = {'size_px': N, 'metres_per_px': S, 'ue_scale': [100 * S, 100 * S, ZS], 'water_level_cm': WATER * 100, 'pool_level_cm': (POOL - 0.6) * 100, 'waterfall_top_cm': jh[0]['top_cm'], 'jharne': jh,
        'height_range_m': [float(h.min()), float(h.max())], 'poi_cm': {k: [v_[0] * 100, v_[1] * 100] for k, v_ in POI.items()}, 'swamps_cm': [[sx_ * 100, sy_ * 100, sr_ * 100] for (sx_, sy_, sr_, se_) in SWAMPS], 'mandir_z_cm': MZ * 100, 'villages_cm': [[vn, vx * 100, vy * 100, vr * 100] for (vn, vx, vy, vr) in VILLAGES], 'roads_cm': road_json,
        'rivers_cm': [[[round(x * 100), round(y * 100), round(zz(x, y) * 100)] for x, y in rp if abs(x) < H * S - 8 and abs(y) < H * S - 8] for rp in rivers + streams]}
meta['river_cm'] = meta['rivers_cm'][0]
json.dump(meta, open(f"{OUT}/Slice_1km_Layout.json", 'w'), indent=1)
print("size km", round(N * S / 1000, 2), "| height m", round(float(h.min()), 1), round(float(h.max()), 1), "| land %", round(float((h > WATER).mean()) * 100), "| land km2", round(float((h > WATER).sum()) * S * S / 1e6, 1), "| jharne top m", [round(j['top_cm'] / 100) for j in jh])
rgb = np.zeros((N, N, 3), np.float32)
col = {'Grass': (90, 130, 60), 'Forest': (35, 80, 40), 'Mud': (110, 85, 60), 'Rock': (125, 122, 115), 'Riverbank': (205, 190, 150), 'Dirt': (170, 140, 100), 'Swamp': (60, 75, 50)}
for k, a in W.items(): rgb += (np.clip(a, 0, None) / tot)[..., None] * np.array(col[k], np.float32)
rgb = np.clip(rgb * np.clip(1 + (gxx - gyy) / S * 0.35, 0.5, 1.6)[..., None], 0, 255)
ds_ = np.minimum(dist_to_polyline(streams[0])[0], dist_to_polyline(streams[1])[0])
riv = (((dr < width) & (h < POOL + 1) & (dj >= 34)) | (ds_ < 9))[..., None]; rgb = np.where(riv, np.array([60, 120, 150], np.float32), rgb)
rgb = np.where((dj < 34)[..., None], np.array([70, 140, 170], np.float32), rgb)
sea = (h <= WATER)[..., None]; rgb = np.where(sea & ~riv, np.array([30, 70, 95], np.float32) * np.clip(1 + (h[..., None] - WATER) / 40, 0.5, 1), rgb)
Image.fromarray(rgb.astype(np.uint8)).save(f"{OUT}/Island_Preview.png")
