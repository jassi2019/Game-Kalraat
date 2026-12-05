"""Heightmap + layer PNGs ko raw files mein badalta hai (Unreal commandlet SBSliceLandscape ke liye).
Run: python Tools/ue_make_slice_raw.py     -> Saved/SliceRaw/*.r16, *.r8
"""
import os, numpy as np
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "Assets", "Map", os.environ.get("KR_MAP", "Island_1km"))
OUT = os.path.join(ROOT, "Saved", "SliceRaw"); os.makedirs(OUT, exist_ok=True)
h = np.asarray(Image.open(os.path.join(SRC, "Slice_1km_Height_1009.png"))).astype("<u2")
assert h.shape[0] == h.shape[1] and (h.shape[0] - 1) % 126 == 0, h.shape     # 1009, 1513, 2017 ...
h.tofile(os.path.join(OUT, "Height.r16"))
names = ["Grass", "Forest", "Mud", "Rock", "Riverbank", "Dirt", "Swamp"]
ws = np.stack([np.asarray(Image.open(os.path.join(SRC, "Layers", f"Slice_1km_{n}.png")).convert("L")).astype(np.int32) for n in names])
ws[0] += 255 - ws.sum(0)          # rounding ka fark Grass mein, taaki total hamesha 255 rahe
ws = np.clip(ws, 0, 255).astype(np.uint8)
for n, w in zip(names, ws): w.tofile(os.path.join(OUT, f"{n}.r8"))
print("OK", OUT, "height min/max", h.min(), h.max(), "weight sum", ws.astype(int).sum(0).min(), ws.astype(int).sum(0).max())
