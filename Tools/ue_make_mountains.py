"""Map ke charon taraf door ke pahadon ka ek halka mesh banata hai -> Saved/Mountains/SM_KR_Mountains.obj
(khiladi wahan nahi jata, ye sirf nazaara hai). Units: cm, Z upar.
"""
import os, numpy as np
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "Saved", "Mountains"); os.makedirs(OUT, exist_ok=True)
N = 161; EXT = 4000.0                      # 8 km x 8 km, 50 m grid
xs = np.linspace(-EXT, EXT, N); X, Y = np.meshgrid(xs, xs)
def fbm(cells, octaves, seed):
    r = np.random.default_rng(seed); acc = np.zeros((N, N), np.float32); amp = 1; tot = 0
    for o in range(octaves):
        c = cells * 2 ** o; s = r.random((c + 1, c + 1)).astype(np.float32)
        acc += amp * np.asarray(Image.fromarray(s).resize((N, N), Image.BICUBIC)); tot += amp; amp *= 0.5
    return acc / tot
def ss(a, b, t): t = np.clip((t - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
d = np.maximum(np.abs(X), np.abs(Y))                       # chaukor doori (map chaukor hai)
ridge = 1 - np.abs(fbm(5, 5, 3) * 2 - 1)                    # nukeeli chotiyan
big = fbm(3, 3, 9)
H = ss(520, 1700, d) * (120 + 380 * big) + ss(650, 2600, d) * ridge ** 2 * 520
H *= 1 - 0.75 * ss(3200, 4000, d)                           # bahar ki taraf dheere neeche
H = np.where(d < 520, -30, H - 6)                           # map ke neeche chhupa rahe
v = np.stack([X, Y, H], -1).reshape(-1, 3) * 100
idx = np.arange(N * N).reshape(N, N)
quads = np.stack([idx[:-1, :-1], idx[:-1, 1:], idx[1:, 1:], idx[1:, :-1]], -1).reshape(-1, 4)
cx = (X[:-1, :-1] + X[1:, 1:]) / 2; cy = (Y[:-1, :-1] + Y[1:, 1:]) / 2
keep = (np.maximum(np.abs(cx), np.abs(cy)) > 470).reshape(-1)   # beech ka hissa (asli terrain) khali
quads = quads[keep]
with open(os.path.join(OUT, "SM_KR_Mountains.obj"), "w") as f:
    f.write("o SM_KR_Mountains\n")
    for p in v: f.write("v %.1f %.1f %.1f\n" % tuple(p))
    for p in v: f.write("vt %.4f %.4f\n" % (p[0] / 12000, p[1] / 12000))
    for a, b, c, e in quads + 1: f.write(f"f {a}/{a} {e}/{e} {c}/{c} {b}/{b}\n")
print("verts", len(v), "quads", len(quads), "max height m", round(float(H.max())), "file", os.path.join(OUT, "SM_KR_Mountains.obj"))
