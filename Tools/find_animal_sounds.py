"""Wikimedia Commons se janwaron ki awaazein dhoondhta hai. Sirf Public Domain / CC0 wali files leta hai.
-> Saved/AudioDL/<species>.<ext> + Saved/AudioDL/credits.json
"""
import os, json, urllib.request, urllib.parse, re
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = os.path.join(ROOT, "Saved", "AudioDL"); os.makedirs(OUT, exist_ok=True)
UA = {"User-Agent": "game-asset-fetch/1.0"}
Q = {"Sher": "lion roar", "Haathi": "elephant trumpet", "Bhediya": "wolf howl", "Kauwa": "crow call", "Suar": "pig grunt", "Magarmach": "crocodile", "DariyaiGhoda": "hippopotamus",
     "Zebra": "zebra", "Hiran": "deer", "Lomdi": "fox bark", "Gainda": "rhinoceros"}
def api(params):
    url = "https://commons.wikimedia.org/w/api.php?" + urllib.parse.urlencode({**params, "format": "json"})
    return json.load(urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=40))
credits = {}
for sp, q in Q.items():
    try: r = api({"action": "query", "generator": "search", "gsrsearch": f"filetype:audio {q}", "gsrnamespace": 6, "gsrlimit": 25, "prop": "imageinfo", "iiprop": "url|size|extmetadata|mime"})
    except Exception as e: print(sp, "ERR", e); continue
    best = None
    for p in (r.get("query", {}).get("pages", {}) or {}).values():
        ii = (p.get("imageinfo") or [{}])[0]; md = ii.get("extmetadata", {}); lic = md.get("LicenseShortName", {}).get("value", "")
        if not re.search(r"public domain|cc0|pd", lic, re.I): continue
        size = ii.get("size", 0)
        if not (15000 < size < 3500000): continue
        score = (1 if re.search(q.split()[0], p["title"], re.I) else 0, -abs(size - 300000))
        if best is None or score > best[0]: best = (score, p["title"], ii["url"], lic, re.sub("<[^>]+>", "", md.get("Artist", {}).get("value", ""))[:80], size)
    if not best: print(sp, "-> koi PD/CC0 file nahi mili"); continue
    ext = best[2].rsplit(".", 1)[-1].lower(); path = os.path.join(OUT, f"{sp}.{ext}")
    try:
        open(path, "wb").write(urllib.request.urlopen(urllib.request.Request(best[2], headers=UA), timeout=90).read())
        credits[sp] = {"title": best[1], "url": best[2], "license": best[3], "author": best[4]}; print(sp, "->", best[1], "|", best[3], "|", best[5] // 1000, "KB")
    except Exception as e: print(sp, "download ERR", e)
json.dump(credits, open(os.path.join(OUT, "credits.json"), "w"), indent=1)
