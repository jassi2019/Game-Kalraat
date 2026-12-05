"""ANDHERA DWEEP - 1 km island slice (samundar ke beech island).
Beech mein pahad + jharne ka kund, paschim mein Purana Gaon, poorab mein Mandir Hill, dakshin mein jahaz ka ghat.
Output: Unreal ke liye 16-bit heightmap (1009x1009, 1 px = 1 m) + layer masks + layout json.
Run: python make_island.py <output_folder>     (32768 = 0 m, 1 unit = 1/128 m, samundar ki satah = -4 m)
"""
import sys, json, numpy as np
from PIL import Image
OUT = sys.argv[1]
N = int(sys.argv[2]) if len(sys.argv) > 2 else 1513; H = N // 2       # 1513 px = 1.5 km (63*24+1, Unreal landscape ke layak)
K = N / 1009.0                                                      # purane 1 km naksha ke muqable failaav
ys, xs = np.mgrid[-H:H+1, -H:H+1].astype(np.float32)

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
        vx, vy = x1 - x0, y1 - y0; L2 = vx * vx + vy * vy
        t = np.clip(((xs - x0) * vx + (ys - y0) * vy) / L2, 0, 1)
        dd = np.hypot(xs - (x0 + t * vx), ys - (y0 + t * vy)); closer = dd < d
        d = np.where(closer, dd, d); tt = np.where(closer, (i + t) / n, tt)
    return d, tt
def catmull(pts, n=12):
    p = [np.array(q, np.float32) for q in pts]; out = []
    for i in range(len(p) - 1):
        a, b, c, d = p[max(i - 1, 0)], p[i], p[i + 1], p[min(i + 2, len(p) - 1)]
        for t in np.linspace(0, 1, n, endpoint=False):
            out.append(0.5 * (2 * b + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (-a + 3 * b - 3 * c + d) * t ** 3))
    out.append(p[-1]); return [tuple(float(v) for v in q) for q in out]
def blur(a, r):
    k = np.arange(-int(3 * r), int(3 * r) + 1); g = np.exp(-k ** 2 / (2 * r * r)); g /= g.sum()
    pad = len(k) // 2; b = np.pad(a, pad, mode='edge').astype(np.float32)
    b = sum(g[i] * b[:, i:i + a.shape[1]] for i in range(len(k)))
    return sum(g[i] * b[i:i + a.shape[0], :] for i in range(len(k)))

POI = {'PuranaGaon': (-340, 105), 'MandirHill': (400, -60), 'EscapeGhat': (-45, 560), 'Jharna': (45, -118), 'Pahad': (30, -290)}
WATER = -4.0
# --- island ki shakal: tedha-medha kinara, bahar samundar ka tal -14 m
r = np.hypot(xs, ys * 1.04)
coast = 610 + 105 * fbm(3, 4, 21) * 2 + 30 * fbm(9, 3, 22) * 2
inland = coast - r                                   # +ve = zameen ke andar (metres)
h = -14 + 10 * smooth(-90, -8, inland)               # samundar ka tal
h += 4.6 * smooth(-10, 22, inland)                   # ret ka kinara (beach) -4 m ke aas-paas se upar
h += 5.0 * smooth(15, 140, inland)                   # andar ki zameen 3-6 m
h += (2.2 * fbm(5, 4, 1) * 2 + 3.0 * fbm(7, 3, 11) * 2) * smooth(20, 90, inland)
# --- beech ka pahad (110 m), nukeela aur chattani
px, py = POI['Pahad']; dp = np.hypot((xs - px) * 0.9, ys - py)
ridge = 1 - np.abs(fbm(6, 4, 31) * 2)
mount = 150 * (1 - smooth(30, 400, dp)) ** 1.35 * (0.82 + 0.3 * ridge) + 9 * fbm(12, 3, 32) * 2 * (1 - smooth(40, 240, dp))
h = np.maximum(h, h + mount * smooth(10, 70, inland))
# --- Mandir Hill (30 m, upar samtal)
mx, my = POI['MandirHill']; dm = np.hypot(xs - mx, ys - my)
h = np.where(dm < 190, np.maximum(h, 30 * (1 - smooth(48, 190, dm)) ** 0.85), h)
h = np.where(dm < 50, 30.0, h)        # mandir parisar ke liye badi samtal jagah
# --- Jharna: pahad ki dakshin deewar mein kata hua kund (pool) 6 m par, peeche oonchi chattan
jx, jy = POI['Jharna']; dj = np.hypot(xs - jx, ys - jy)
POOL = 6.0
f = smooth(26, 40, dj); h = h * f + (POOL - 1.6 * (1 - smooth(0, 26, dj))) * (1 - f)
# --- Nadi: kund se dakshin-poorab hote hue samundar tak, dheere-dheere neeche
river_pts = catmull([(jx, jy + 8), (80, 15), (180, 135), (225, 285), (320, 405), (450, 520), (570, 630), (700, 740)])
dr, tr = dist_to_polyline(river_pts)
width = 9 + 7 * tr + 2.5 * (fbm(6, 2, 5) + 0.5)
bed = (POOL - 1.2) * (1 - tr) ** 1.6 + (WATER - 2.5) * (1 - (1 - tr) ** 1.6)
bank = smooth(width, width + 26, dr)
carve = np.minimum(h, bed + 5.5 * smooth(0, 1, (dr - width) / 26.0))
h = np.where(dj < 30, h, h * bank + carve * (1 - bank))
h = np.where((dr < width) & (dj >= 30), np.minimum(h, bed), h)
# --- Purana Gaon: 3 m par samtal maidan
gx, gy = POI['PuranaGaon']; dg = np.hypot(xs - gx, ys - gy)
f = smooth(105, 160, dg); h = h * f + (3.0 + 0.25 * fbm(32, 2, 6)) * (1 - f)
# --- Jahaz ka ghat: kinare par ret ka samtal hissa, paani mein dheere utarta hua
ex, ey = POI['EscapeGhat']; de = np.hypot(xs - ex, ys - ey)
f = smooth(38, 75, de); ghat = np.clip(-0.8 - np.clip(ys - ey, 0, 60) * 0.11, WATER - 2.5, -0.8)
h = h * f + ghat * (1 - f)
# --- Daldal: nadi ke muhane ke paas
sw = np.zeros((N, N), np.float32)
SWAMPS = [(375, 350, 95, 1.5), (-520, -230, 110, 1.3), (350, -400, 85, 1.6), (-150, 400, 70, 1.4), (120, 230, 55, 1.2)]   # x, y, radius, lambai   (nadi ka muhana, paschim, uttar-poorab, dakshin, beech)
for (sx_, sy_, sr_, se_) in SWAMPS:
    ds = np.hypot((xs - sx_) / se_, ys - sy_)
    sw = np.maximum(sw, (1 - smooth(sr_ * 0.4, sr_, ds)) * smooth(5, 40, inland) * (dp > 230) * (dg > 150) * (dm > 185))
h = h * (1 - sw) + (WATER + 0.35 + 0.9 * fbm(40, 2, 12) * 2) * sw
# --- Khet: gaon ke paas
fields = np.zeros((N, N), np.float32)
for (fx, fy, fw, fh_, ang) in [(-170, 170, 70, 45, 0.2), (-200, -20, 60, 40, -0.15), (-130, 70, 55, 45, 0.05), (-285, 290, 65, 35, 0.35), (-480, 20, 60, 45, 0.4), (-230, 330, 55, 40, -0.2)]:
    ca, sa = np.cos(ang), np.sin(ang); lx = (xs - fx) * ca + (ys - fy) * sa; ly = -(xs - fx) * sa + (ys - fy) * ca
    inside = ((np.abs(lx) < fw / 2) & (np.abs(ly) < fh_ / 2)).astype(np.float32)
    bund = inside * (((np.abs(lx) > fw / 2 - 1.2) | (np.abs(ly) > fh_ / 2 - 1.2)) | (np.abs(lx % 15 - 7.5) > 6.9)).astype(np.float32)
    lvl = float(h[int(fy) + H, int(fx) + H])
    h = h * (1 - inside) + (lvl - 0.2 + 0.45 * bund) * inside
    fields = np.maximum(fields, inside)
# --- Raste
roads = {
 'Road_Gaon_Ghat':   ([(gx, gy), (-285, 255), (-180, 390), (-90, 495), (ex, ey - 8)], 4.0),
 'Road_Gaon_Jharna': ([(gx, gy), (-225, 30), (-105, -15), (-15, -45), (jx - 6, jy + 40)], 2.0),
 'Road_Gaon_Mandir': ([(-105, -15), (30, 90), (150, 30), (285, -15), (mx - 46, my + 8)], 2.5),
}
road_mask = np.zeros((N, N), np.float32); road_json = {}
for name, (pts, half) in roads.items():
    sp = catmull(pts, 10); d, _ = dist_to_polyline(sp)
    m = (1 - smooth(half, half + 6, d)) * (dr > width + 2); road_mask = np.maximum(road_mask, 1 - smooth(half * 0.8, half + 1.5, d))
    h = h * (1 - m) + (blur(h, 6) - 0.15) * m
    road_json[name] = [[round(x * 100), round(y * 100)] for x, y in sp]
h = np.where(dm < 50, 30.0, h)
h = blur(h, 1.3)
# --- export
v = np.clip(32768 + h * 128, 0, 65535).astype(np.uint16)
Image.fromarray(v).save(f"{OUT}/Slice_1km_Height_1009.png"); np.save(f"{OUT}/height_m.npy", h.astype(np.float32))
gyy, gxx = np.gradient(h); slope = np.degrees(np.arctan(np.hypot(gxx, gyy)))
land = smooth(WATER - 0.2, WATER + 2.5, h)
W = {}
W['Rock'] = smooth(30, 42, slope) + smooth(70, 110, h) * 0.9 + (dm < 52) * 0.8 + (1 - smooth(20, 52, dj)) * 2.5 * (h > POOL + 1.5)      # kund ki deewarein pakki chattan
W['Riverbank'] = (1 - smooth(WATER + 1.2, WATER + 4.0, h)) * 1.6 + (1 - smooth(width + 1, width + 14, dr)) * (1 - smooth(30, 42, slope)) * 0.8 * (dj > 50)      # ret / kankar
W['Mud'] = (1 - smooth(width + 10, width + 28, dr)) * 0.45 * (fbm(20, 3, 7) + 0.6) * land + fields * 1.2
W['Swamp'] = sw * 1.3
W['Dirt'] = road_mask * land + (1 - smooth(80, 130, dg)) * 0.7 * (fbm(24, 3, 8) + 0.7) + (1 - smooth(30, 55, de)) * 0.3
jungle = np.clip(fbm(10, 3, 13) * 2.0 + 0.75, 0, 1)
W['Forest'] = 1.35 * jungle * land * smooth(12, 45, inland) * (1 - fields) * (1 - road_mask) * smooth(100, 140, dg) * smooth(40, 65, de) * (1 - smooth(80, 125, h) * 0.8) * (dm > 58)
W['Grass'] = np.full((N, N), 0.30, np.float32) * land
tot = sum(np.clip(a, 0, None) for a in W.values()) + 1e-6
for k, a in W.items():
    Image.fromarray((np.clip(a, 0, None) / tot * 255).astype(np.uint8)).save(f"{OUT}/Layers/Slice_1km_{k}.png")
top = float(h[int(jy) - 34 + H, int(jx) + H])
meta = {'size_px': N, 'metres_per_px': 1, 'ue_scale': [100, 100, 100], 'water_level_cm': WATER * 100, 'pool_level_cm': (POOL - 0.5) * 100,
        'waterfall_top_cm': round(top * 100), 'height_range_m': [float(h.min()), float(h.max())], 'poi_cm': {k: [v[0] * 100, v[1] * 100] for k, v in POI.items()},
        'swamps_cm': [[sx_ * 100, sy_ * 100, sr_ * 100] for (sx_, sy_, sr_, se_) in SWAMPS], 'roads_cm': road_json, 'river_cm': [[round(x * 100), round(y * 100), round(float(h[int(round(y)) + H, int(round(x)) + H]) * 100)] for x, y in river_pts if abs(x) < H and abs(y) < H]}
json.dump(meta, open(f"{OUT}/Slice_1km_Layout.json", 'w'), indent=1)
frac = float((h > WATER).mean())
print("height range m", round(float(h.min()), 1), round(float(h.max()), 1), "| land %", round(frac * 100), "| waterfall top m", round(top, 1), "pool", POOL)
# jaldi dekhne ke liye rangeen naksha
rgb = np.zeros((N, N, 3), np.float32)
col = {'Grass': (90, 130, 60), 'Forest': (35, 80, 40), 'Mud': (110, 85, 60), 'Rock': (130, 130, 125), 'Riverbank': (205, 190, 150), 'Dirt': (170, 140, 100), 'Swamp': (60, 75, 50)}
for k, a in W.items(): rgb += (np.clip(a, 0, None) / tot)[..., None] * np.array(col[k], np.float32)
shade = np.clip(1 + (gxx - gyy) * 0.35, 0.55, 1.5)[..., None]; rgb = np.clip(rgb * shade, 0, 255)
sea = (h <= WATER)[..., None]; rgb = np.where(sea, np.array([30, 70, 95], np.float32) * np.clip(1 + (h[..., None] - WATER) / 25, 0.5, 1), rgb)
Image.fromarray(rgb.astype(np.uint8)).save(f"{OUT}/Island_Preview.png")
