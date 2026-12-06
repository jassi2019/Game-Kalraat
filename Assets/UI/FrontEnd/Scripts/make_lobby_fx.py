"""Lobby ki chamak: upar/neeche ke gradient, START ke peeche glow, Season banner.
Run: python make_lobby_fx.py -> Assets/UI/FrontEnd/T_FE_Grad*.png, T_FE_Glow.png, T_FE_Banner_S1.png
Banner ki base: game ka apna screenshot (banner_base_island.png).
"""
import os, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageEnhance
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.dirname(HERE)
F = "C:/Windows/Fonts/"

def grad(name, up):
    im = Image.new("RGBA", (8, 256))
    for y in range(256):
        t = y / 255.0
        a = (1 - t) if not up else t
        im.paste((0, 0, 0, int(255 * (a ** 1.6))), (0, y, 8, y + 1))
    im.save(os.path.join(OUT, name)); print(name)

def glow():
    W, H = 512, 256
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0)); px = im.load()
    for y in range(H):
        for x in range(W):
            dx = (x - W / 2) / (W / 2); dy = (y - H / 2) / (H / 2)
            d = math.sqrt(dx * dx + dy * dy)
            a = max(0.0, 1 - d) ** 2.2
            px[x, y] = (255, 200, 60, int(255 * a))
    im.save(os.path.join(OUT, "T_FE_Glow.png")); print("T_FE_Glow.png")

def banner():
    W, H = 720, 300
    base = Image.open(os.path.join(HERE, "banner_base_island.png")).convert("RGB")
    bw, bh = base.size
    cw = int(bw * 0.80)                                   # daayen kone ka minimap kaato
    base = base.crop((0, int(bh * 0.22), cw, int(bh * 0.22) + int(cw * H / W)))
    base = base.resize((W, H), Image.LANCZOS)
    base = ImageEnhance.Brightness(base).enhance(1.25)
    base = ImageEnhance.Color(base).enhance(1.3)
    im = base.convert("RGBA")
    # baayen se laal-kaala parda (text padhne layak)
    ov = Image.new("RGBA", (W, H)); d = ImageDraw.Draw(ov)
    for x in range(W):
        t = x / W
        a = int(255 * max(0, 0.92 - t * 1.15))
        d.line([(x, 0), (x, H)], fill=(40, 0, 0, a))
    for y in range(H):
        t = y / H
        d.line([(0, y), (W, y)], fill=(0, 0, 0, int(140 * t * t)))
    im = Image.alpha_composite(im, ov)
    d = ImageDraw.Draw(im)
    small = ImageFont.truetype(F + "bahnschrift.ttf", 22); big = ImageFont.truetype(F + "impact.ttf", 62); mid = ImageFont.truetype(F + "segoeuib.ttf", 21)
    d.rounded_rectangle((28, 30, 168, 62), 6, fill=(255, 194, 40, 255))
    d.text((40, 33), "SEASON 1", font=small, fill=(25, 15, 5, 255))
    for o in ((3, 3),): d.text((28 + o[0], 74 + o[1]), "KAALRAAT\nUTSAV", font=big, fill=(0, 0, 0, 170), spacing=-4)
    d.text((28, 74), "KAALRAAT\nUTSAV", font=big, fill=(240, 236, 228, 255), spacing=-4)
    d.text((30, 232), "Ship drop  |  Bots  |  Swim to shore", font=mid, fill=(255, 205, 80, 255))
    # kinara
    d.rounded_rectangle((1, 1, W - 2, H - 2), 10, outline=(255, 194, 40, 200), width=3)
    mask = Image.new("L", (W, H), 0); ImageDraw.Draw(mask).rounded_rectangle((0, 0, W - 1, H - 1), 12, fill=255)
    im.putalpha(mask)
    im.save(os.path.join(OUT, "T_FE_Banner_S1.png")); print("T_FE_Banner_S1.png")

grad("T_FE_GradDown.png", False)
grad("T_FE_GradUp.png", True)
glow()
banner()
