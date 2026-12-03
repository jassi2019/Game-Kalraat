"""KAALRAAT 1 km vertical slice terrain (Purana Gaon, Mandir Hill, Escape Ghat).
Outputs a UE-ready 16-bit heightmap (1009x1009, 1 px = 1 m) + landscape layer weight maps.
UE import: Landscape > Import from file, Scale X/Y = 100, Z = 100  (1 height unit = 1/128 m, 32768 = 0 m)
Coordinates below are in metres, UE axes: X = column (east), Y = row (south). Map centre = (0,0).
Run: python make_terrain.py <out_dir>"""
import sys, json, numpy as np
from PIL import Image, ImageFilter
OUT = sys.argv[1]
N = 1009; H = N // 2
rng = np.random.default_rng(42)
ys, xs = np.mgrid[-H:H+1, -H:H+1].astype(np.float32)        # metres

def fbm(cells, octaves, seed):
    r = np.random.default_rng(seed); acc = np.zeros((N, N), np.float32); amp = 1; tot = 0
    for o in range(octaves):
        c = cells * 2 ** o; s = r.random((c + 1, c + 1)).astype(np.float32)
        img = Image.fromarray(s).resize((N, N), Image.BICUBIC)
        acc += amp * np.asarray(img); tot += amp; amp *= 0.5
    return acc / tot - 0.5

def smooth(a, b, t): t = np.clip((t - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)

def dist_to_polyline(pts):
    d = np.full((N, N), 1e9, np.float32)
    for (x0, y0), (x1, y1) in zip(pts[:-1], pts[1:]):
        vx, vy = x1 - x0, y1 - y0; L2 = vx * vx + vy * vy
        t = np.clip(((xs - x0) * vx + (ys - y0) * vy) / L2, 0, 1)
        d = np.minimum(d, np.hypot(xs - (x0 + t * vx), ys - (y0 + t * vy)))
    return d

def catmull(pts, n=12):
    p = [np.array(q, np.float32) for q in pts]; out = []
    for i in range(len(p) - 1):
        a, b, c, d = p[max(i - 1, 0)], p[i], p[i + 1], p[min(i + 2, len(p) - 1)]
        for t in np.linspace(0, 1, n, endpoint=False):
            out.append(0.5 * (2 * b + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (-a + 3 * b - 3 * c + d) * t ** 3))
    out.append(p[-1]); return [tuple(q) for q in out]

POI = {'PuranaGaon': (-200, 0), 'MandirHill': (300, -250), 'EscapeGhat': (250, 200)}
WATER = -4.0
# --- base: gentle rolling ground + jungle hills rising toward the edges (enclosed bowl)
h = 1.2 * fbm(4, 5, 1) * 2
edge = np.maximum(np.abs(xs), np.abs(ys)) / H
h += smooth(0.74, 1.0, edge) * (18 + 26 * (fbm(3, 4, 2) + 0.5))
# mid-scale rolling ground for cover in the open area
h += 3.5 * fbm(6, 3, 11) * 2 * (1 - smooth(0.7, 0.9, edge))
h += smooth(0.55, 0.85, edge) * 6 * fbm(8, 4, 3)
# --- Mandir Hill: 25 m peak with flat temple top and a stair ramp from the south-west
mx, my = POI['MandirHill']; dm = np.hypot(xs - mx, ys - my)
hill = 25 * (1 - smooth(18, 140, dm)) ** 0.8 + 4 * fbm(16, 3, 4) * (1 - smooth(22, 130, dm)) * smooth(18, 40, dm)
h = np.maximum(h, hill)
h = np.where(dm < 20, 25.0, h)
# --- River (south-east), Escape Ghat on its north bank
river_pts = catmull([(-260, 520), (-60, 430), (120, 340), (265, 255), (390, 225), (520, 200)])
dr = dist_to_polyline(river_pts)
width = 26 + 8 * (fbm(6, 2, 5) + 0.5)
bed = WATER - 3.0 * (1 - smooth(0, width, dr))
bank = smooth(width, width + 35, dr)
h = h * bank + np.minimum(h, bed) * (1 - bank)
h = np.where(dr < width, np.minimum(h, bed), h)
# --- Purana Gaon: flat village plateau at 0 m
gx, gy = POI['PuranaGaon']; dg = np.hypot(xs - gx, ys - gy)
f = smooth(80, 125, dg); h = h * f + (0.0 + 0.25 * fbm(32, 2, 6)) * (1 - f)
# --- Escape Ghat: platform at -1 m sloping to water
ex, ey = POI['EscapeGhat']; de = np.hypot(xs - ex, ys - ey)
f = smooth(40, 70, de); ghat = np.clip(-1.0 - (dr < width + 30) * (width + 30 - dr) * 0.12, WATER - 0.5, -1.0)
h = h * f + ghat * (1 - f)
# --- Swamp (daldal): low marshy basin by the river, west of the ghat, with shallow pools
sx_, sy_ = -120, 330; ds = np.hypot((xs - sx_) / 1.6, ys - sy_)
sw = 1 - smooth(40, 95, ds)
h = h * (1 - sw) + (WATER + 0.35 + 0.9 * fbm(40, 2, 12) * 2) * sw
# --- Khet (fields) east/south of the village: flat terraces with bunds
fields = np.zeros((N, N), np.float32)
for (fx, fy, fw, fh_, ang) in [(-90, 40, 60, 40, 0.2), (-110, -70, 50, 35, -0.15), (-40, -20, 45, 45, 0.05), (-150, 110, 55, 30, 0.35)]:
    ca, sa = np.cos(ang), np.sin(ang); lx = (xs - fx) * ca + (ys - fy) * sa; ly = -(xs - fx) * sa + (ys - fy) * ca
    inside = ((np.abs(lx) < fw / 2) & (np.abs(ly) < fh_ / 2)).astype(np.float32)
    bund = inside * (((np.abs(lx) > fw / 2 - 1.2) | (np.abs(ly) > fh_ / 2 - 1.2)) | (np.abs(lx % 15 - 7.5) > 6.9)).astype(np.float32)
    lvl = float(h[int(fy) + H, int(fx) + H])
    h = h * (1 - inside) + (lvl - 0.2 + 0.45 * bund) * inside
    fields = np.maximum(fields, inside)
# --- Roads: carve + flatten along 3 main routes
roads = {
 'Road_PG_MH_Main': ([(-200, 0), (-100, -50), (0, -120), (150, -180), (282, -232)], 5.0),
 'Road_PG_EG_Dirt': ([(-200, 0), (-100, 80), (0, 150), (150, 180), (250, 200)], 1.5),
 'Road_MH_EG_Hill': ([(318, -232), (350, -100), (320, 50), (280, 150), (250, 200)], 1.75),
}
road_mask = np.zeros((N, N), np.float32); road_json = {}
def blur(a, r):
    k = np.arange(-int(3 * r), int(3 * r) + 1); g = np.exp(-k ** 2 / (2 * r * r)); g /= g.sum()
    pad = len(k) // 2; b = np.pad(a, pad, mode='edge').astype(np.float32)
    b = sum(g[i] * b[:, i:i + a.shape[1]] for i in range(len(k)))   # horizontal
    return sum(g[i] * b[i:i + a.shape[0], :] for i in range(len(k)))  # vertical
for name, (pts, half) in roads.items():
    sp = catmull(pts, 10); d = dist_to_polyline(sp)
    m = 1 - smooth(half, half + 6, d); road_mask = np.maximum(road_mask, 1 - smooth(half * 0.8, half + 1.5, d))
    h = h * (1 - m) + (blur(h, 6) - 0.15) * m
    road_json[name] = [[round(float(x) * 100), round(float(y) * 100)] for x, y in sp]
h = np.where(dm < 20, 25.0, h)
h = blur(h, 1.2)
# --- export heightmap
v = np.clip(32768 + h * 128, 0, 65535).astype(np.uint16)
Image.fromarray(v).save(f"{OUT}/Slice_1km_Height_1009.png")
np.save(f"{OUT}/height_m.npy", h.astype(np.float32))
# --- layer weights (0-255), normalised
gyy, gxx = np.gradient(h); slope = np.degrees(np.arctan(np.hypot(gxx, gyy)))
W = {}
W['Rock'] = smooth(28, 40, slope) + (dm < 22) * 0.8
W['Riverbank'] = (1 - smooth(width + 2, width + 25, dr)) * (1 - smooth(28, 40, slope))
W['Mud'] = (1 - smooth(width + 20, width + 45, dr)) * 0.6 * (fbm(20, 3, 7) + 0.6) + fields * 1.2
W['Swamp'] = sw * 1.3
W['Dirt'] = road_mask + (1 - smooth(60, 95, dg)) * 0.7 * (fbm(24, 3, 8) + 0.7) + (1 - smooth(35, 60, de)) * 0.5
W['Forest'] = smooth(0.62, 0.82, edge) * (fbm(10, 3, 9) + 0.8) + np.clip(fbm(14, 3, 13) * 2.2 - 0.15, 0, 1) * 0.9 * (1 - fields) * (1 - smooth(18, 45, dm) * 0 - (dm < 30)) * (1 - road_mask) * smooth(70, 100, dg) * smooth(45, 70, de)
W['Grass'] = np.full((N, N), 0.35, np.float32)
tot = sum(np.clip(a, 0, None) for a in W.values()) + 1e-6
for k, a in W.items():
    Image.fromarray((np.clip(a, 0, None) / tot * 255).astype(np.uint8)).save(f"{OUT}/Layers/Slice_1km_{k}.png")
meta = {'size_px': N, 'metres_per_px': 1, 'ue_scale': [100, 100, 100], 'water_level_cm': WATER * 100,
        'height_range_m': [float(h.min()), float(h.max())], 'poi_cm': {k: [v[0] * 100, v[1] * 100] for k, v in POI.items()},
        'roads_cm': road_json, 'river_cm': [[round(float(x) * 100), round(float(y) * 100)] for x, y in river_pts]}
json.dump(meta, open(f"{OUT}/Slice_1km_Layout.json", 'w'), indent=1)
print("height range m", round(float(h.min()), 2), round(float(h.max()), 2))
