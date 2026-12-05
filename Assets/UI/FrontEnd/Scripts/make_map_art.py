"""Khel ke andar ka naksha (BGMI jaisa): island ki tasveer + 500 m grid (A-J, 1-10) + jagahon ke naam. -> Assets/UI/Map/T_Map_Island.png"""
import os, json
from PIL import Image, ImageDraw, ImageFont, ImageEnhance, ImageFilter
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))
SRC = os.path.join(ROOT, "Assets", "Map", "Island_5km"); OUT = os.path.join(ROOT, "Assets", "UI", "Map"); os.makedirs(OUT, exist_ok=True)
L = json.load(open(os.path.join(SRC, "Slice_1km_Layout.json"))); S = L["metres_per_px"]; N = L["size_px"]; SIZE_M = N * S
R = 2048
im = Image.open(os.path.join(SRC, "Island_Preview.png")).convert("RGB").resize((R, R), Image.LANCZOS)
im = ImageEnhance.Color(im).enhance(0.75); im = ImageEnhance.Brightness(im).enhance(0.92)
d = ImageDraw.Draw(im, "RGBA")
def px(xm, ym): return ((xm / SIZE_M + 0.5) * R, (ym / SIZE_M + 0.5) * R)
step = R / (SIZE_M / 500.0)                                           # 500 m ka khana
f_grid = ImageFont.truetype("C:/Windows/Fonts/bahnschrift.ttf", 26)
n = int(round(SIZE_M / 500.0))
for i in range(1, n):
    x = i * step; d.line([(x, 0), (x, R)], fill=(255, 255, 255, 46), width=2); d.line([(0, x), (R, x)], fill=(255, 255, 255, 46), width=2)
for i in range(n):
    d.text((i * step + step / 2 - 8, 6), "ABCDEFGHIJ"[i], font=f_grid, fill=(255, 255, 255, 150)); d.text((8, i * step + step / 2 - 14), str(i + 1), font=f_grid, fill=(255, 255, 255, 150))
f_big = ImageFont.truetype("C:/Windows/Fonts/bahnschrift.ttf", 40); f_sm = ImageFont.truetype("C:/Windows/Fonts/bahnschrift.ttf", 30)
P = {k: v for k, v in L["poi_cm"].items()}
names = {"PuranaGaon": "PURANA GAON", "PaschimGaon": "PASCHIM GAON", "PoorabGaon": "POORAB GAON", "UttarGaon": "UTTAR GAON", "MandirHill": "KAAL MANDIR",
         "EscapeGhat": "JAHAZ GHAT", "Jharna": "PASCHIMI JHARNA", "Jharna2": "POORVI JHARNA", "Pahad": "KAAL SHIKHAR"}
def label(xm, ym, text, font, col=(255, 236, 200, 255), dot=True):
    x, y = px(xm, ym)
    if dot: d.ellipse((x - 7, y - 7, x + 7, y + 7), fill=(200, 30, 30, 255), outline=(0, 0, 0, 255), width=2)
    bb = d.textbbox((0, 0), text, font=font); w = bb[2] - bb[0]
    d.text((x - w / 2, y + 12), text, font=font, fill=col, stroke_width=4, stroke_fill=(0, 0, 0, 230))
for k, t in names.items():
    if k in P: label(P[k][0] / 100, P[k][1] / 100, t, f_big if k in ("PuranaGaon", "MandirHill", "Pahad") else f_sm)
for i, (x, y, r) in enumerate(L.get("swamps_cm", [])): label(x / 100, y / 100, ["MAUT KA DALDAL", "KAALA DALDAL", "SARP DALDAL", "BHOOTIYA DALDAL", "CHHUPA DALDAL"][i % 5], f_sm, (170, 230, 170, 255))
im.save(os.path.join(OUT, "T_Map_Island.png")); im.resize((1024, 1024)).save(os.path.join(ROOT, "Saved", "Shots", "map_preview.png")); print("map", SIZE_M, "m")
