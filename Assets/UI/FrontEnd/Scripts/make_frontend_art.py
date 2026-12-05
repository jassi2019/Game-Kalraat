"""Splash / Login / Lobby ki tasveerein banata hai (logo, backgrounds, kirdaar ki parchhai). Map ke apne screenshots se.
Run: python make_frontend_art.py   -> Assets/UI/FrontEnd/*.png
"""
import os, numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageEnhance
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))       # Assets/UI/FrontEnd/Scripts -> project
OUT = os.path.join(ROOT, "Assets", "UI", "FrontEnd"); SHOTS = os.path.join(ROOT, "Saved", "Screenshots", "WindowsEditor")
F = "C:/Windows/Fonts/"
def font(name, size, idx=0):
    return ImageFont.truetype(F + name, size, index=idx)
W, H = 1920, 1080
def horror_bg(src, out, crop=None, red=0.18, dark=0.55):
    im = Image.open(os.path.join(SHOTS, src)).convert("RGB")
    if crop: im = im.crop(crop)
    im = im.resize((W, H), Image.LANCZOS).filter(ImageFilter.GaussianBlur(1.2))
    a = np.asarray(im).astype(np.float32) / 255
    g = a.mean(2, keepdims=True); a = a * 0.45 + g * 0.55                          # feeka
    a[..., 0] += red * g[..., 0] * 0.6; a[..., 2] *= 0.92                           # halka laal
    y, x = np.mgrid[0:H, 0:W]; v = 1 - 0.85 * (((x - W / 2) / (W * 0.62)) ** 2 + ((y - H / 2) / (H * 0.62)) ** 2)
    a = a * np.clip(v, 0.05, 1)[..., None] * dark
    rng = np.random.default_rng(1); a += rng.normal(0, 0.018, a.shape)              # film grain
    Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).save(os.path.join(OUT, out)); print(out)
def logo(out, w=1600, h=560):
    """English logo: KAALRAAT (khoon jaisa laal, chamak ke saath) + ANDHERA DWEEP."""
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    f1 = font("impact.ttf", 300); t1 = "KAALRAAT"; bb = d.textbbox((0, 0), t1, font=f1); x0 = (w - (bb[2] - bb[0])) // 2 - bb[0]
    glow = Image.new("RGBA", (w, h), (0, 0, 0, 0)); gd = ImageDraw.Draw(glow); gd.text((x0, 20), t1, font=f1, fill=(210, 12, 12, 255))
    glow = glow.filter(ImageFilter.GaussianBlur(24)); im = Image.alpha_composite(im, glow); im = Image.alpha_composite(im, glow)
    d = ImageDraw.Draw(im); d.text((x0, 20), t1, font=f1, fill=(176, 16, 16, 255), stroke_width=4, stroke_fill=(25, 0, 0, 255))
    # khoon ki boondein
    import random; random.seed(4)
    for k in range(9):
        x = x0 + random.randint(40, bb[2] - bb[0] - 40); y = random.randint(300, 330); L = random.randint(25, 90)
        d.rounded_rectangle((x, y, x + 9, y + L), radius=4, fill=(150, 10, 10, 255)); d.ellipse((x - 3, y + L - 6, x + 12, y + L + 9), fill=(150, 10, 10, 255))
    f3 = font("bahnschrift.ttf", 58); t3 = "A N D H E R A   D W E E P"; bb = d.textbbox((0, 0), t3, font=f3); d.text(((w - (bb[2] - bb[0])) // 2, 440), t3, font=f3, fill=(226, 214, 196, 255))
    im.save(os.path.join(OUT, out)); print(out)
def studio(out):
    im = Image.new("RGB", (W, H), (0, 0, 0)); d = ImageDraw.Draw(im)
    f = font("bahnschrift.ttf", 84); t = "STORMBREAKER  GAMES"; bb = d.textbbox((0, 0), t, font=f); d.text(((W - (bb[2] - bb[0])) // 2, H // 2 - 60), t, font=f, fill=(236, 230, 220))
    f2 = font("bahnschrift.ttf", 30); t2 = "P R E S E N T S"; bb = d.textbbox((0, 0), t2, font=f2); d.text(((W - (bb[2] - bb[0])) // 2, H // 2 + 50), t2, font=f2, fill=(150, 30, 30))
    d.line([(W // 2 - 260, H // 2 + 36), (W // 2 + 260, H // 2 + 36)], fill=(150, 30, 30), width=3)
    im.save(os.path.join(OUT, out)); print(out)
def silhouette(out, female):
    w, h = 600, 1100; im = Image.new("RGBA", (w, h), (0, 0, 0, 0)); d = ImageDraw.Draw(im); c = (12, 10, 10, 235); cx = w // 2
    d.ellipse((cx - 70, 60, cx + 70, 220), fill=c)                                                   # sir
    d.rectangle((cx - 30, 210, cx + 30, 260), fill=c)                                                # gardan
    if female:
        d.polygon([(cx - 120, 270), (cx + 120, 270), (cx + 95, 560), (cx + 210, 1060), (cx - 210, 1060), (cx - 95, 560)], fill=c)     # saree
        d.polygon([(cx + 60, 270), (cx + 150, 300), (cx + 30, 620)], fill=(90, 8, 8, 235))                                         # pallu
        d.ellipse((cx + 30, 60, cx + 110, 140), fill=c)                                                                            # joda
    else:
        d.polygon([(cx - 140, 270), (cx + 140, 270), (cx + 120, 820), (cx - 120, 820)], fill=c)                                    # kurta
        d.rectangle((cx - 95, 800, cx - 15, 1060), fill=c); d.rectangle((cx + 15, 800, cx + 95, 1060), fill=c)                     # pajama
        d.polygon([(cx - 140, 270), (cx - 190, 640), (cx - 150, 650), (cx - 100, 320)], fill=c); d.polygon([(cx + 140, 270), (cx + 190, 640), (cx + 150, 650), (cx + 100, 320)], fill=c)
    glow = im.filter(ImageFilter.GaussianBlur(18)); a = np.asarray(glow).copy(); a[..., 0] = 140; a[..., 1] = 10; a[..., 2] = 10
    out_im = Image.alpha_composite(Image.fromarray(a), im); out_im.save(os.path.join(OUT, out)); print(out)
os.makedirs(OUT, exist_ok=True)
horror_bg("t_aerial.png", "T_FE_Splash_BG.png", dark=0.45)
horror_bg("y_kuan.png", "T_FE_Login_BG.png", dark=0.5)
horror_bg("x_pahad.png", "T_FE_Lobby_BG.png", dark=0.62, red=0.1)
logo("T_FE_Logo.png"); studio("T_FE_Studio.png"); silhouette("T_FE_Char_Male.png", False); silhouette("T_FE_Char_Female.png", True)
# preview: sab ek saath
bg = Image.open(os.path.join(OUT, "T_FE_Splash_BG.png")).convert("RGBA"); lg = Image.open(os.path.join(OUT, "T_FE_Logo.png")).resize((1100, 385))
bg.alpha_composite(lg, ((W - 1100) // 2, 300)); bg.convert("RGB").resize((960, 540)).save(os.path.join(ROOT, "Saved", "Shots", "fe_splash_preview.png"))
