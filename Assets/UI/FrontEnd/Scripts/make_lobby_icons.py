"""BGMI-style lobby ke liye apne (original) icons + button tasveerein banata hai.
Run: python make_lobby_icons.py   -> Assets/UI/FrontEnd/T_FE_Ico_*.png, T_FE_Btn_*.png
Sab safed line-icons (Slate mein rang badla ja sakta hai), 4x bada bana kar chhota kiya (smooth).
"""
import os, math
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))))
OUT = os.path.join(ROOT, "Assets", "UI", "FrontEnd")
S = 512                     # kaam ka size; save 128
Wt = (255, 255, 255, 255)
L = 30                      # line ki motai


def canvas():
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im)


def save(im, name, size=128):
    im.resize((size, size), Image.LANCZOS).save(os.path.join(OUT, name)); print(name)


def rr(d, box, r, **kw):
    d.rounded_rectangle(box, r, **kw)


def ico_avatar():
    im, d = canvas()
    d.ellipse((176, 70, 336, 230), fill=Wt)
    d.pieslice((86, 250, 426, 590), 180, 360, fill=Wt)
    save(im, "T_FE_Ico_Avatar.png")


def ico_friends():
    im, d = canvas()
    for ox, a in ((-70, 150), (70, 255)):
        c = (255, 255, 255, a)
        d.ellipse((196 + ox, 90, 316 + ox, 210), fill=c)
        d.pieslice((136 + ox, 240, 376 + ox, 480), 180, 360, fill=c)
    save(im, "T_FE_Ico_Friends.png")


def ico_mail():
    im, d = canvas()
    rr(d, (60, 120, 452, 392), 30, outline=Wt, width=L)
    d.line((80, 140, 256, 280, 432, 140), fill=Wt, width=L, joint="curve")
    save(im, "T_FE_Ico_Mail.png")


def ico_gear():
    im, d = canvas()
    c = 256
    pts = []
    for i in range(16):
        a = math.pi * 2 * i / 16
        r = 200 if i % 2 == 0 else 150
        for da in (-0.12, 0.12):
            pts.append((c + r * math.cos(a + da), c + r * math.sin(a + da)))
    d.polygon(pts, fill=Wt)
    d.ellipse((c - 70, c - 70, c + 70, c + 70), fill=(0, 0, 0, 0))
    save(im, "T_FE_Ico_Settings.png")


def ico_bell():
    im, d = canvas()
    d.pieslice((116, 80, 396, 360), 180, 360, fill=Wt)
    d.polygon([(116, 220), (396, 220), (440, 380), (72, 380)], fill=Wt)
    d.ellipse((216, 380, 296, 460), fill=Wt)
    save(im, "T_FE_Ico_Notice.png")


def ico_gift():
    im, d = canvas()
    rr(d, (80, 200, 432, 440), 20, fill=Wt)
    rr(d, (60, 150, 452, 220), 16, fill=Wt)
    d.rectangle((236, 150, 276, 440), fill=(0, 0, 0, 0))
    d.ellipse((140, 60, 250, 160), outline=Wt, width=L)
    d.ellipse((262, 60, 372, 160), outline=Wt, width=L)
    save(im, "T_FE_Ico_Events.png")


def ico_mission():
    im, d = canvas()
    rr(d, (100, 60, 412, 452), 30, outline=Wt, width=L)
    for y in (160, 256, 352):
        d.line((150, y, 190, y + 30, 250, y - 30), fill=Wt, width=24, joint="curve")
        d.line((280, y, 370, y), fill=Wt, width=24)
    save(im, "T_FE_Ico_Mission.png")


def ico_shop():
    im, d = canvas()
    d.polygon([(90, 180), (422, 180), (392, 460), (120, 460)], fill=Wt)
    d.arc((170, 60, 342, 250), 180, 360, fill=Wt, width=L)
    save(im, "T_FE_Ico_Shop.png")


def ico_wardrobe():          # T-shirt
    im, d = canvas()
    d.polygon([(176, 70), (336, 70), (460, 160), (400, 250), (360, 220), (360, 450), (152, 450), (152, 220), (112, 250), (52, 160)], fill=Wt)
    d.chord((206, 40, 306, 130), 0, 180, fill=(0, 0, 0, 0))
    save(im, "T_FE_Ico_Wardrobe.png")


def ico_crate():
    im, d = canvas()
    d.polygon([(256, 60), (452, 150), (256, 240), (60, 150)], fill=(255, 255, 255, 200))
    d.polygon([(60, 170), (246, 255), (246, 460), (60, 370)], fill=Wt)
    d.polygon([(266, 255), (452, 170), (452, 370), (266, 460)], fill=(255, 255, 255, 170))
    save(im, "T_FE_Ico_Crate.png")


def ico_clan():
    im, d = canvas()
    d.polygon([(256, 50), (440, 120), (420, 300), (256, 462), (92, 300), (72, 120)], fill=Wt)
    d.polygon([(256, 130), (290, 220), (380, 220), (308, 275), (335, 365), (256, 310), (177, 365), (204, 275), (132, 220), (222, 220)], fill=(0, 0, 0, 0))
    save(im, "T_FE_Ico_Clan.png")


def ico_pass():              # trophy
    im, d = canvas()
    d.pieslice((136, 40, 376, 330), 0, 180, fill=Wt)
    d.rectangle((136, 60, 376, 185), fill=Wt)
    d.arc((60, 80, 190, 240), 90, 270, fill=Wt, width=24)
    d.arc((322, 80, 452, 240), 270, 90, fill=Wt, width=24)
    d.rectangle((226, 320, 286, 400), fill=Wt)
    rr(d, (150, 400, 362, 460), 14, fill=Wt)
    save(im, "T_FE_Ico_Pass.png")


def ico_chat():
    im, d = canvas()
    rr(d, (50, 80, 462, 360), 60, fill=Wt)
    d.polygon([(130, 340), (230, 340), (120, 450)], fill=Wt)
    for x in (160, 256, 352):
        d.ellipse((x - 26, 194, x + 26, 246), fill=(0, 0, 0, 0))
    save(im, "T_FE_Ico_Chat.png")


def ico_plus():
    im, d = canvas()
    d.ellipse((40, 40, 472, 472), outline=Wt, width=22)
    d.rectangle((236, 140, 276, 372), fill=Wt)
    d.rectangle((140, 236, 372, 276), fill=Wt)
    save(im, "T_FE_Ico_Plus.png")


def ico_coin():              # sona (apna "Gold")
    im, d = canvas()
    d.ellipse((40, 40, 472, 472), fill=(240, 180, 40, 255))
    d.ellipse((90, 90, 422, 422), fill=(255, 214, 90, 255))
    f = ImageFont.truetype("C:/Windows/Fonts/arialbd.ttf", 230)
    d.text((256, 262), "G", font=f, fill=(170, 110, 10, 255), anchor="mm")
    save(im, "T_FE_Ico_Gold.png")


def ico_gem():               # apna premium "Kaal Shard"
    im, d = canvas()
    d.polygon([(256, 40), (440, 200), (256, 472), (72, 200)], fill=(200, 40, 50, 255))
    d.polygon([(256, 40), (440, 200), (256, 200)], fill=(255, 110, 110, 255))
    d.polygon([(256, 40), (72, 200), (256, 200)], fill=(235, 70, 80, 255))
    save(im, "T_FE_Ico_Shard.png")


def ico_check():
    im, d = canvas()
    d.line((110, 270, 220, 380, 410, 150), fill=Wt, width=60, joint="curve")
    save(im, "T_FE_Ico_Check.png")


def ico_server():            # globe
    im, d = canvas()
    d.ellipse((50, 50, 462, 462), outline=Wt, width=26)
    d.ellipse((160, 50, 352, 462), outline=Wt, width=22)
    d.line((60, 256, 452, 256), fill=Wt, width=22)
    d.line((256, 50, 256, 462), fill=Wt, width=22)
    save(im, "T_FE_Ico_Server.png")


def ico_back():
    im, d = canvas()
    d.line((320, 80, 150, 256, 320, 432), fill=Wt, width=60, joint="curve")
    save(im, "T_FE_Ico_Back.png")


def btn_gradient(name, top, bottom, w=512, h=160, r=18):
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    g = Image.new("RGBA", (w, h))
    gd = ImageDraw.Draw(g)
    for y in range(h):
        t = y / (h - 1)
        gd.line((0, y, w, y), fill=tuple(int(top[i] * (1 - t) + bottom[i] * t) for i in range(3)) + (255,))
    # upar halki chamak
    hl = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(hl).rectangle((0, 0, w, h // 2), fill=(255, 255, 255, 40))
    g = Image.alpha_composite(g, hl)
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w - 1, h - 1), r, fill=255)
    im.paste(g, (0, 0), mask)
    im.save(os.path.join(OUT, name)); print(name)


if __name__ == "__main__":
    for fn in (ico_avatar, ico_friends, ico_mail, ico_gear, ico_bell, ico_gift, ico_mission, ico_shop, ico_wardrobe,
               ico_crate, ico_clan, ico_pass, ico_chat, ico_plus, ico_coin, ico_gem, ico_check, ico_server, ico_back):
        fn()
    btn_gradient("T_FE_Btn_Yellow.png", (255, 222, 90), (240, 160, 20))
    btn_gradient("T_FE_Btn_Dark.png", (60, 64, 72), (28, 30, 36))
