# KAALRAAT: 1 km test map (vertical slice), blockout v2

![map](../../../Docs/Images/Map_1km_v2_Labeled.png)

| Area | Position (m, centre = 0,0) | Detail |
|---|---|---|
| Purana Gaon | (-200, 0) | Flat village plateau at 0 m, 12 houses (placeholders), well |
| Khet (fields) | around village | 4 flat terraced fields with bunds |
| Mandir Hill | (300, -250) | 25 m hill, flat top for temple, rocky sides |
| Escape Ghat | (250, 200) | Platform at -1 m, steps down to river |
| Nadi (river) | south-east edge | Water level -4 m, bed -7 m |
| Daldal (swamp) | (-120, 330) | Marshy basin with shallow pools |
| Jungle | edges + clusters | Enclosing hills up to ~35 m, tree clusters for cover |

Roads: Gaon -> Mandir (main, 10 m), Gaon -> Ghat (dirt, 3 m), Mandir -> Ghat (hill path, 3.5 m).

## Files
| File | Use |
|---|---|
| `Slice_1km_Height_1009.png` | 16-bit heightmap for Unreal Landscape (1009 x 1009, 1 px = 1 m) |
| `Layers/Slice_1km_*.png` | Paint layers: Grass, Forest, Mud, Rock, Riverbank, Dirt, Swamp |
| `Slice_1km_Layout.json` | POI, road and river coordinates in cm (for placing actors) |
| `Scripts/make_terrain.py` | Regenerates everything (`python make_terrain.py .`) |
| `Scripts/preview_blender.py` | Blender preview render |

## Unreal import (UE 5.8)
Landscape mode -> Manage -> Import from File -> `Slice_1km_Height_1009.png`
- Scale: X 100, Y 100, Z 100  (heights then match: 32768 = 0 m)
- Location: (0, 0, 0) and add a Water Body at Z = -400 cm for the river
- Import each layer PNG onto the matching landscape layer
