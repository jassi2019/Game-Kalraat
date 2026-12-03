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

# Outfit (field jacket, shirt, jeans): muted, muddy
c = load(f"{U}/clothes/male_casualsuit05/male_casualsuit05_diffuse.png")
blue = np.clip((c[..., 2] - np.maximum(c[..., 0], c[..., 1])) * 4, 0, 1)[..., None]
c = c * (1 - blue) + desat(c, 0.7) * np.array([0.62, 0.62, 0.68]) * blue
c = grime(desat(c, 0.35) * 0.85, 0.55)
save(c, f"{O}/T_Survivor_Outfit_BC.png")
# Shoes: worn dark brown
sh = load(f"{U}/clothes/shoes05/shoes05_diffuse.png")
save(grime((desat(sh, 1.0) ** 1.3) * np.array([0.45, 0.34, 0.25]) + 0.03, 0.6), f"{O}/T_Survivor_Shoes_BC.png")
# Gamchha: faded red/white checks
N = 1024; img = np.zeros((N, N, 3), np.float32); img[:] = (0.55, 0.08, 0.07); x = np.arange(N)
for period, width, col in [(128, 14, (0.86, 0.82, 0.74)), (128, 4, (0.86, 0.82, 0.74)), (64, 3, (0.15, 0.12, 0.25))]:
    m = (x % period) < width
    img[m] = img[m] * 0.4 + np.array(col) * 0.6; img[:, m] = img[:, m] * 0.4 + np.array(col) * 0.6
save(grime(img * (0.85 + 0.15 * noise(N, N, 64, 2)[..., None]), 0.45), f"{O}/T_Gamchha_BC.png")
# Skin: wheatish Indian tone + stubble (beard mask drawn in UV space of MakeHuman base mesh)
S = 2048; k = S / 1024
def E(d, cx, cy, rx, ry, f): d.ellipse([(cx-rx)*k, (cy-ry)*k, (cx+rx)*k, (cy+ry)*k], fill=f)
mm = Image.new('L', (S, S), 0); d = ImageDraw.Draw(mm)
E(d, 980, 520, 62, 175, 255)                       # chin + jaw
for s in (-1, 1): E(d, 955, 520+s*178, 44, 48, 220); E(d, 910, 520+s*212, 34, 20, 170)  # rear jaw, sideburns
E(d, 912, 520, 9, 52, 210); E(d, 936, 520, 17, 42, 0)  # moustache, lips cut-out
mk = (np.asarray(mm.filter(ImageFilter.GaussianBlur(12))).astype(np.float32) / 255)[..., None]
src = load(f"{U}/skins/young_caucasian_male/young_lightskinned_male_diffuse.png")
soft = np.asarray(Image.fromarray((src * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2))).astype(np.float32) / 255
sk = (desat(src * 0.45 + soft * 0.55, 0.22) ** 1.08) * np.array([0.83, 0.66, 0.52])
dots = (rng.random((S, S)) > 0.5).astype(np.float32)
dots = np.asarray(Image.fromarray((dots * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8))).astype(np.float32) / 255
stub = sk * (0.55 - 0.25 * dots[..., None]) * np.array([0.95, 0.9, 0.88])
save(sk * (1 - mk * 0.8) + stub * (mk * 0.8), f"{O}/T_Survivor_Skin_BC.png")
print("textures ok")
