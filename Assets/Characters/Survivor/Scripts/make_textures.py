"""KAALRAAT Survivor textures. Run with normal Python (needs Pillow + numpy):
    python make_textures.py "<MPFB user data dir>" "<output Textures dir>"
Source textures: MakeHuman system assets (CC0)."""
import sys, numpy as np
from PIL import Image, ImageDraw, ImageFilter
U, O = sys.argv[1], sys.argv[2]
rng = np.random.default_rng(7)
def load(p): return np.asarray(Image.open(p).convert('RGB')).astype(np.float32) / 255
def save(a, p): Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).save(p)
def desat(a, s): g = (a @ np.array([0.3, 0.59, 0.11]))[..., None]; return a * (1 - s) + g * s
def noise(h, w, cells, octv=4):
    acc = np.zeros((h, w), np.float32); amp = 1; tot = 0
    for o in range(octv):
        c = cells * (2 ** o); small = rng.random((c, c)).astype(np.float32)
        acc += amp * np.asarray(Image.fromarray((small * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)).astype(np.float32) / 255
        tot += amp; amp *= 0.5
    return acc / tot
def grime(a, strength, col=(0.42, 0.33, 0.24)):
    h, w, _ = a.shape; n = np.clip((noise(h, w, 6) - 0.45) * 2.2, 0, 1)[..., None]
    return a * (1 - strength * n) + np.array(col) * a * strength * n * 0.9

# Outfit (field jacket, shirt, jeans): olive stained jacket, dirty jeans
c = load(f"{U}/clothes/male_casualsuit05/male_casualsuit05_diffuse.png")
H_, W_, _ = c.shape
r, g, b = c[..., 0], c[..., 1], c[..., 2]
blue = np.clip((b - np.maximum(r, g)) * 4, 0, 1)[..., None]
sat = c.max(-1) - c.min(-1)
bluezone = np.asarray(Image.fromarray((blue[..., 0] * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(31))).astype(np.float32) / 255
jacket = ((g >= r - 0.01) & (sat < 0.12) & (c.mean(-1) > 0.08) & (bluezone < 0.05)).astype(np.float32)
jacket = np.asarray(Image.fromarray((jacket * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(2))).astype(np.float32)[..., None] / 255
lum = (c @ np.array([0.3, 0.59, 0.11]))[..., None]
olive = (lum ** 0.95) * np.array([0.78, 0.92, 0.48])
st = noise(H_, W_, 10); st2 = noise(H_, W_, 40)
stains = np.clip((st - 0.5) * 3, 0, 1)[..., None]; worn = np.clip((st2 - 0.62) * 4, 0, 1)[..., None]
olive = olive * (1 - 0.55 * stains) + np.array([0.10, 0.11, 0.06]) * 0.55 * stains
olive = olive * (1 - 0.35 * worn) + np.array([0.55, 0.55, 0.38]) * lum * 0.35 * worn
jeans = desat(c, 0.55) * np.array([0.66, 0.70, 0.80])
c = c * (1 - blue) + jeans * blue
c = desat(c, 0.25) * 0.9
c = c * (1 - jacket) + olive * jacket
c = grime(c, 0.5)
save(c, f"{O}/T_Survivor_Outfit_BC.png")
# Boots (shoes03): brown leather, muddy
sh = load(f"{U}/clothes/shoes03/shoes03_diffuse.png")
l = desat(sh, 1.0)
l = (l - l.min()) / (l.max() - l.min() + 1e-6)
boots = (0.25 + 0.85 * l ** 0.8) * np.array([0.60, 0.40, 0.23])
mud = np.clip((noise(*sh.shape[:2], 8) - 0.5) * 3, 0, 1)[..., None]
boots = boots * (1 - 0.5 * mud) + np.array([0.33, 0.27, 0.19]) * 0.5 * mud
save(grime(boots, 0.4), f"{O}/T_Survivor_Boots_BC.png")
# Gamchha: red/white gingham with fringe. X = along length, Y = across. RGBA (alpha = fringe threads)
GW, GH = 4096, 512
x = np.arange(GW)[None, :]; y = np.arange(GH)[:, None]
cw = 44                                              # check size in px (~1.5 cm)
red_x = ((x // cw) % 2 == 0); red_y = ((y // cw) % 2 == 0)
base = np.array([0.93, 0.90, 0.84]); red = np.array([0.72, 0.07, 0.09])
img = np.where((red_x & red_y)[..., None], red, np.where((red_x ^ red_y)[..., None], base * 0.45 + red * 0.55, base))
weave = ((x % 4 < 2) ^ (y % 4 < 2)).astype(np.float32)[..., None]
img = img * (0.92 + 0.08 * weave) * (0.88 + 0.12 * noise(GH, GW, 32, 2)[..., None])
img = grime(img, 0.35, (0.5, 0.42, 0.33))
alpha = np.ones((GH, GW), np.float32)
fr = 150                                            # fringe length at both ends
threads = ((y % 10) < 6).astype(np.float32) * np.ones((1, GW))
jag = (rng.random((GH, 1)) * 40).astype(int)
for side in (0, 1):
    xs = np.arange(fr) if side == 0 else np.arange(GW - fr, GW)
    d_ = (fr - xs) if side == 0 else (xs - (GW - fr) + 1)
    cut = d_[None, :] > (fr - jag)                  # ragged thread ends
    alpha[:, xs] = threads[:, xs] * (~cut)
rgba = np.concatenate([np.clip(img, 0, 1), alpha[..., None]], -1)
Image.fromarray((rgba * 255).astype(np.uint8)).save(f"{O}/T_Gamchha_BC.png")
# Skin: wheatish Indian tone + stubble (beard mask drawn in UV space of MakeHuman base mesh)
S = 2048; k = S / 1024
def E(d, cx, cy, rx, ry, f): d.ellipse([(cx-rx)*k, (cy-ry)*k, (cx+rx)*k, (cy+ry)*k], fill=f)
mm = Image.new('L', (S, S), 0); d = ImageDraw.Draw(mm)
E(d, 975, 520, 70, 182, 255)                       # chin + jaw
for s in (-1, 1): E(d, 955, 520+s*178, 44, 48, 220); E(d, 910, 520+s*212, 34, 20, 170)  # rear jaw, sideburns
E(d, 912, 520, 9, 52, 210); E(d, 936, 520, 17, 42, 0)  # moustache, lips cut-out
mk = (np.asarray(mm.filter(ImageFilter.GaussianBlur(12))).astype(np.float32) / 255)[..., None]
src = load(f"{U}/skins/young_caucasian_male/young_lightskinned_male_diffuse.png")
soft = np.asarray(Image.fromarray((src * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2))).astype(np.float32) / 255
sk = (desat(src * 0.45 + soft * 0.55, 0.22) ** 1.08) * np.array([0.83, 0.66, 0.52])
dots = (rng.random((S, S)) > 0.5).astype(np.float32)
dots = np.asarray(Image.fromarray((dots * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8))).astype(np.float32) / 255
stub = sk * (0.30 - 0.18 * dots[..., None]) * np.array([0.9, 0.85, 0.82])
save(sk * (1 - mk * 0.95) + stub * (mk * 0.95), f"{O}/T_Survivor_Skin_BC.png")
print("textures ok")
