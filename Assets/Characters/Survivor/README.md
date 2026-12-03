# Survivor (player character, male)

Semi-realistic Indian survivor for KAALRAAT: wheatish skin, stubble, short black hair,
muddy field jacket + jeans, worn boots, red/white **gamchha**.

| File | Kya hai |
|---|---|
| `Survivor.blend` | Blender file: body, Game Engine rig (UE-style bones), clothes, gamchha |
| `Textures/` | Edited textures (skin, outfit, shoes, gamchha) |
| `Scripts/make_textures.py` | Textures dobara banane ke liye |
| `Scripts/build_survivor.py` | Poora character dobara banane ke liye (Blender 5.3 + MPFB) |

**Source assets:** MakeHuman system assets, CC0 (commercial use free).

Rebuild:
```
python Scripts/make_textures.py "<MPFB user data>" Textures
blender -b --python Scripts/build_survivor.py -- preview.png
```
