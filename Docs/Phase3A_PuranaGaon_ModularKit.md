# KAALRAAT — Phase 3A: Purana Gaon Modular Kit Specification

**Date:** 2026-08-15
**Target Engine:** Unreal Engine 5.8
**Platforms:** Windows, Android (mobile-first)
**Style:** Abandoned Indian Village + Horror Survival

---

## Conventions

### Naming Convention

```
SM_PG_{AssetName}          — Static Mesh
SM_PG_{AssetName}_LOD{N}   — LOD mesh (LOD0 = highest)
UCX_PG_{AssetName}         — Simple convex collision
UBX_PG_{AssetName}         — Box collision
USP_PG_{AssetName}         — Sphere collision
UCP_PG_{AssetName}         — Capsule collision
MI_PG_{MaterialName}       — Material Instance
T_PG_{TextureName}_{Type}  — Texture (BC=BaseColor, N=Normal, ORM=OccRoughMetal)
```

**PG = Purana Gaon prefix** — identifies assets belonging to this POI kit.

### Pivot Rules

- **ALL assets:** Origin at bottom-center of the mesh
- **Walls:** Origin at bottom-left corner (looking at the face)
- **Floors/Roofs:** Origin at bottom corner (for grid snapping)
- **Doors/Windows:** Origin at bottom-center of the frame opening
- **Stairs:** Origin at bottom of the lowest step
- **Pillars:** Origin at bottom-center

### Grid Snapping

- Primary grid: **100cm** (1 meter)
- Sub-grid: **50cm** for half-segments
- All modular pieces MUST snap cleanly at 100cm intervals
- Wall height: **300cm** (one floor = 3m)
- Wall thickness: **30cm** standard, **25cm** mud walls
- Floor-to-floor height: **300cm**
- Door opening: **120cm wide x 220cm tall** (centered in wall)
- Window opening: **100cm wide x 100cm tall** (bottom at 120cm from floor)

### Blender Settings

```
Scene Units: Metric
Scale: 0.01 (so 1 Blender unit = 1cm in UE)
Export Format: FBX 2020
Forward: -Y Forward
Up: Z Up
Apply Transform: YES
Smoothing: Face
```

---

## Materials (7 shared PBR materials)

All assets share from this material palette. Each material has 3 texture maps.

| # | Material Name | Texture Size | Description |
|---|---|---|---|
| 1 | MI_PG_Plaster | 1024x1024 | Off-white/beige cracked plaster, common village wall surface |
| 2 | MI_PG_Concrete | 1024x1024 | Grey weathered concrete, exposed in damaged areas |
| 3 | MI_PG_Brick | 1024x1024 | Old reddish-brown brick, exposed where plaster is broken |
| 4 | MI_PG_Wood | 1024x1024 | Aged dark wood, doors/floors/stairs/pillars |
| 5 | MI_PG_Metal | 512x512 | Rusted iron, window bars/hinges/hardware |
| 6 | MI_PG_RoofTile | 1024x1024 | Terracotta clay roof tiles, weathered |
| 7 | MI_PG_Thatch | 1024x1024 | Dried straw/thatch roofing |

### Texture Maps per Material

```
T_PG_{Name}_BC.png   — Base Color (sRGB)
T_PG_{Name}_N.png    — Normal Map (Linear)
T_PG_{Name}_ORM.png  — Packed: Occlusion(R), Roughness(G), Metallic(B) (Linear)
```

### Material Slots in Meshes

Each mesh assigns materials by slot name (not by index) so UE can auto-assign Material Instances:

- Slot `Plaster` → MI_PG_Plaster
- Slot `Concrete` → MI_PG_Concrete
- Slot `Brick` → MI_PG_Brick
- Slot `Wood` → MI_PG_Wood
- Slot `Metal` → MI_PG_Metal
- Slot `RoofTile` → MI_PG_RoofTile
- Slot `Thatch` → MI_PG_Thatch

---

## 12 Core Modular Assets

### 1. Village_Wall

| Property | Value |
|---|---|
| Mesh Name | SM_PG_Wall |
| Dimensions | 400 x 30 x 300 cm |
| Poly Budget LOD0 | 120–200 tris |
| Materials | Plaster (front/back), Concrete (top edge), Brick (exposed patches) |
| Collision | UBX — simple box (400 x 30 x 300) |
| LODs | LOD0: Full detail, LOD1: 60% at 2000cm, LOD2: 30% at 5000cm |
| Pivot | Bottom-left corner, front face |
| Notes | Flat wall panel. Front face has plaster with subtle crack detail. Back face simpler. Top edge shows concrete cap. Two small patches of exposed brick (geometry, not just texture) for visual interest. Beveled edges to catch light. |

**Variants:**
- `SM_PG_Wall` — Standard 4m wall
- `SM_PG_Wall_Half` — 2m wall (half segment)
- `SM_PG_Wall_Door` — 4m wall with 120x220cm door cutout centered
- `SM_PG_Wall_Window` — 4m wall with 100x100cm window cutout at 120cm height

### 2. Village_Wall_Corner

| Property | Value |
|---|---|
| Mesh Name | SM_PG_WallCorner |
| Dimensions | 30 x 30 x 300 cm (L-shaped corner) |
| Poly Budget LOD0 | 40–80 tris |
| Materials | Plaster, Concrete (corner edge) |
| Collision | UBX — box (30 x 30 x 300) |
| LODs | LOD0: Full, LOD1: 50% at 3000cm |
| Pivot | Bottom at the inner corner vertex |
| Notes | L-shaped corner piece connecting two perpendicular walls. Slightly rounded outer corner edge. Fills the gap where two wall segments meet at 90 degrees. |

### 3. Village_Floor

| Property | Value |
|---|---|
| Mesh Name | SM_PG_Floor |
| Dimensions | 400 x 400 x 10 cm |
| Poly Budget LOD0 | 40–80 tris |
| Materials | Concrete (stone floor variant), Wood (wooden floor variant) |
| Collision | UBX — box (400 x 400 x 10) |
| LODs | LOD0: Full, LOD1: 50% at 3000cm |
| Pivot | Bottom corner |
| Notes | Flat floor tile. Stone variant has subtle crack lines and uneven surface. Wood variant has plank pattern (6–8 planks across 4m). Both have slight edge bevels. |

**Variants:**
- `SM_PG_Floor_Stone` — Stone/concrete ground floor
- `SM_PG_Floor_Wood` — Wooden upper story floor

### 4. Village_Roof

| Property | Value |
|---|---|
| Mesh Name | SM_PG_Roof |
| Dimensions | 400 x 400 x 150 cm (sloped) |
| Poly Budget LOD0 | 150–300 tris |
| Materials | RoofTile (tiled variant), Thatch (thatch variant) |
| Collision | UBX — angled box approximation |
| LODs | LOD0: Full, LOD1: 50% at 2000cm, LOD2: 20% at 5000cm |
| Pivot | Bottom edge (eave side) |
| Notes | Single-slope roof panel. Tile variant has rows of terracotta tiles with some broken/missing. Thatch variant has layered straw bundles. Both overhang the wall by 30cm on the eave side. |

**Variants:**
- `SM_PG_Roof_Tile` — Terracotta tile roof (150cm rise)
- `SM_PG_Roof_Thatch` — Thatched roof (120cm rise)
- `SM_PG_Roof_Flat` — Flat terrace roof (20cm thick, walkable)

### 5. Village_Door

| Property | Value |
|---|---|
| Mesh Name | SM_PG_Door |
| Dimensions | 100 x 10 x 210 cm |
| Poly Budget LOD0 | 60–120 tris |
| Materials | Wood (panels), Metal (hinges, handle) |
| Collision | UBX — box (100 x 10 x 210) |
| LODs | LOD0: Full, LOD1: 50% at 2000cm |
| Pivot | Bottom-left edge (hinge side) — for rotation/opening |
| Notes | Wooden door with 4–6 panels. Iron strap hinges visible. Simple ring handle. Aged wood texture with grain visible. |

**Variants:**
- `SM_PG_Door` — Intact wooden door
- `SM_PG_Door_Broken` — Broken door (hanging from one hinge, angled, partial planks missing)
- `SM_PG_DoorFrame` — Door frame only (120 x 30 x 220cm), fits in wall cutout

### 6. Village_Window

| Property | Value |
|---|---|
| Mesh Name | SM_PG_Window |
| Dimensions | 100 x 30 x 100 cm |
| Poly Budget LOD0 | 40–80 tris |
| Materials | Concrete (frame), Metal (bars) |
| Collision | UBX — box (100 x 30 x 100) |
| LODs | LOD0: Full, LOD1: 50% at 2000cm |
| Pivot | Bottom-center of the frame |
| Notes | Window frame with concrete/stone surround. Iron bars variant has 4 vertical bars. Open variant has no bars. Frame fits into wall cutout (100x100cm). |

**Variants:**
- `SM_PG_WindowFrame` — Frame only (open)
- `SM_PG_WindowBars` — Frame with iron bars

### 7. Village_Stair

| Property | Value |
|---|---|
| Mesh Name | SM_PG_Stair |
| Dimensions | 300 x 100 x 300 cm (one floor height) |
| Poly Budget LOD0 | 200–400 tris |
| Materials | Concrete (stone stair), Wood (wooden stair) |
| Collision | Per-poly (stepped collision for foot placement) |
| LODs | LOD0: Full, LOD1: 60% at 2000cm |
| Pivot | Bottom of lowest step |
| Notes | 10 steps, each 30cm rise x 30cm run. Stone variant has solid risers. Wood variant has open risers with side stringers. Both have slight wear on step edges. Width: 100cm (single person). |

**Variants:**
- `SM_PG_Stair_Stone` — Interior stone staircase
- `SM_PG_Stair_Wood` — External wooden staircase (250 x 80 x 300cm, open risers)

### 8. Village_Pillar

| Property | Value |
|---|---|
| Mesh Name | SM_PG_Pillar |
| Dimensions | 40 x 40 x 300 cm |
| Poly Budget LOD0 | 30–60 tris |
| Materials | Concrete (stone), Wood (wooden) |
| Collision | UCP — capsule (radius 20, height 300) |
| LODs | LOD0: Full, LOD1: 50% at 3000cm |
| Pivot | Bottom-center |
| Notes | Square cross-section pillar. Stone variant has chamfered corners and a simple capital at the top. Wood variant has round cross-section (30cm diameter) with slight taper. |

**Variants:**
- `SM_PG_Pillar_Stone` — Square stone pillar (40x40x300)
- `SM_PG_Pillar_Wood` — Round wooden pillar (30cm diameter x 300)

### 9. Village_Fence

| Property | Value |
|---|---|
| Mesh Name | SM_PG_Fence |
| Dimensions | 400 x 10 x 120 cm |
| Poly Budget LOD0 | 40–80 tris |
| Materials | Wood (wooden fence), Concrete (stone fence/low wall) |
| Collision | UBX — box (400 x 10 x 120) for wood, (400 x 30 x 100) for stone |
| LODs | LOD0: Full, LOD1: 50% at 3000cm |
| Pivot | Bottom-left corner |
| Notes | Wooden fence: vertical planks (8–10) with horizontal rails top and bottom. Some planks slightly rotated or missing for aged look. Stone fence: solid low wall 100cm tall x 30cm thick. |

**Variants:**
- `SM_PG_Fence_Wood` — Wooden fence (400 x 10 x 120)
- `SM_PG_Fence_Stone` — Low stone wall (400 x 30 x 100)

### 10. Village_ShopFront

| Property | Value |
|---|---|
| Mesh Name | SM_PG_ShopFront |
| Dimensions | 400 x 30 x 300 cm |
| Poly Budget LOD0 | 200–400 tris |
| Materials | Plaster (wall), Wood (shutters, counter), Metal (hardware) |
| Collision | Per-poly (complex shape with counter and shutters) |
| LODs | LOD0: Full, LOD1: 50% at 2000cm |
| Pivot | Bottom-left corner |
| Notes | Village shop frontage. Wide opening (300cm) with a wooden counter at 90cm height. Folding wooden shutters on either side (can be modeled half-open). Small signboard bracket above opening. Back wall is standard plaster. This replaces one wall segment in a building front. |

### 11. Village_BrokenWall

| Property | Value |
|---|---|
| Mesh Name | SM_PG_WallBroken |
| Dimensions | 400 x 30 x 300 cm (partial — top is irregular) |
| Poly Budget LOD0 | 200–350 tris |
| Materials | Plaster, Brick (exposed), Concrete (broken edge) |
| Collision | Per-poly (irregular top edge) |
| LODs | LOD0: Full, LOD1: 50% at 2000cm, LOD2: 25% at 5000cm |
| Pivot | Bottom-left corner |
| Notes | Same footprint as standard wall but the top 30–60% is broken away irregularly. Exposed brick visible at the break line. Rubble suggestion at the base. Provides gameplay cover (can shoot over the broken top). Creates horror atmosphere. Good for ruin buildings. |

### 12. Village_Gate

| Property | Value |
|---|---|
| Mesh Name | SM_PG_Gate |
| Dimensions | 300 x 40 x 350 cm |
| Poly Budget LOD0 | 150–300 tris |
| Materials | Concrete (arch), Brick (accents), Metal (gate hardware) |
| Collision | UBX — two pillars (40x40x350 each) + arch top box |
| LODs | LOD0: Full, LOD1: 50% at 2000cm |
| Pivot | Bottom-center of the opening |
| Notes | Stone archway gate marking compound/lane entrances. Two square pillars (40x40cm) connected by a semicircular arch at top. Opening width: 220cm (allows one person + clearance). Decorative keystone at arch center. Can have an optional iron gate mesh attached. |

---

## LOD Strategy

| LOD | Tri Reduction | Screen Size Threshold | Use Distance (approx) |
|---|---|---|---|
| LOD0 | 100% (base) | 1.0 – 0.5 | 0 – 2000cm |
| LOD1 | 50–60% | 0.5 – 0.2 | 2000 – 5000cm |
| LOD2 | 25–30% | 0.2 – 0.05 | 5000 – 15000cm |

### LOD Guidelines

- LOD1: Remove small bevels, merge coplanar faces, simplify decorative elements
- LOD2: Reduce to box/slab shapes, remove all surface detail geometry
- LOD transitions must not pop visually — test in UE with camera movement
- Mobile: May force LOD1 as default on Android (via scalability settings)

---

## Collision Rules

| Collision Type | When to Use | Example |
|---|---|---|
| UBX (Box) | Flat surfaces, walls, floors, roofs | Wall, Floor, Fence |
| UCP (Capsule) | Cylindrical shapes | Pillar |
| USP (Sphere) | Round objects | — |
| Per-poly | Complex traversable geometry | Stairs, ShopFront, BrokenWall |

### Collision Guidelines

- Simple collision preferred over per-poly wherever possible
- Per-poly collision ONLY for shapes players walk on/through with irregular geometry
- Collision meshes must be separate objects in Blender named `UCX_*` / `UBX_*`
- Collision must NOT extend beyond the visual mesh
- Door pivots must allow 90-degree swing without collision overlap
- Window bars must block projectiles (collision required)
- Stairs must have per-step collision for foot placement (not a ramp)

---

## Unreal Engine Import Settings

### FBX Import Settings

```
Import Mesh: YES
Skeletal Mesh: NO
Import Materials: YES (create slots, assign in UE)
Import Textures: NO (import textures separately)
Auto Generate Collision: NO (using custom collision)
Combine Meshes: NO
Transform:
  Import Translation: 0, 0, 0
  Import Rotation: 0, 0, 0
  Import Uniform Scale: 1.0
Convert Scene: YES
Force Front XAxis: NO
```

### LOD Import

- Import each LOD as a separate FBX OR use Blender LOD naming convention:
  - `SM_PG_Wall_LOD0`, `SM_PG_Wall_LOD1`, `SM_PG_Wall_LOD2`
- Set LOD screen sizes in UE after import

### Content Browser Organization

```
Content/
└── Environment/
    └── PuranaGaon/
        ├── Meshes/
        │   ├── SM_PG_Wall.uasset
        │   ├── SM_PG_WallCorner.uasset
        │   ├── SM_PG_Floor_Stone.uasset
        │   └── ...
        ├── Materials/
        │   ├── MI_PG_Plaster.uasset
        │   ├── MI_PG_Concrete.uasset
        │   └── ...
        └── Textures/
            ├── T_PG_Plaster_BC.uasset
            ├── T_PG_Plaster_N.uasset
            ├── T_PG_Plaster_ORM.uasset
            └── ...
```

---

## Mobile Considerations

1. **Total tri count per building:** Target 2000–4000 tris for a complete small house (4 walls + floor + roof + door + window)
2. **Material count per building:** Max 3–4 material slots. Plaster/Brick can be one atlas texture
3. **Draw calls:** Modular pieces sharing the same material will batch — keep material count low
4. **Texture memory:** 1024x1024 max for modular textures. Consider texture atlas for small pieces
5. **LOD aggressiveness:** On mobile, LOD1 may be the default. Ensure LOD1 still reads well
6. **Instancing:** Identical meshes with identical materials will auto-instance in UE. The modular kit maximizes this
7. **Lightmap UV:** Channel 1, no overlapping UVs, adequate padding (4px at 64x64 lightmap resolution)

---

## Poly Budget Summary

| Asset | LOD0 Tris | LOD1 Tris | LOD2 Tris |
|---|---|---|---|
| Village_Wall (+ variants) | 120–200 | 60–100 | 30–50 |
| Village_WallCorner | 40–80 | 20–40 | — |
| Village_Floor (per variant) | 40–80 | 20–40 | — |
| Village_Roof (per variant) | 150–300 | 75–150 | 30–60 |
| Village_Door (per variant) | 60–120 | 30–60 | — |
| Village_Window (per variant) | 40–80 | 20–40 | — |
| Village_Stair (per variant) | 200–400 | 120–240 | — |
| Village_Pillar (per variant) | 30–60 | 15–30 | — |
| Village_Fence (per variant) | 40–80 | 20–40 | — |
| Village_ShopFront | 200–400 | 100–200 | — |
| Village_BrokenWall | 200–350 | 100–175 | 50–90 |
| Village_Gate | 150–300 | 75–150 | — |

**Total kit LOD0 (all variants): ~2500–5000 tris**
**A single small house (4 walls + floor + roof + door + 2 windows): ~700–1200 tris LOD0**

---

## Blender File Organization

```
Assets/Blender/PuranaGaon/
├── PG_ModularKit.blend          — All 12 core modules + variants + collision
├── Scripts/
│   └── pg_modular_kit_gen.py    — Blender Python script to generate base geometry
└── Export/
    ├── SM_PG_Wall.fbx
    ├── SM_PG_Wall_Half.fbx
    ├── SM_PG_Wall_Door.fbx
    ├── SM_PG_Wall_Window.fbx
    ├── SM_PG_WallCorner.fbx
    ├── SM_PG_WallBroken.fbx
    ├── SM_PG_Floor_Stone.fbx
    ├── SM_PG_Floor_Wood.fbx
    ├── SM_PG_Roof_Tile.fbx
    ├── SM_PG_Roof_Thatch.fbx
    ├── SM_PG_Roof_Flat.fbx
    ├── SM_PG_Door.fbx
    ├── SM_PG_Door_Broken.fbx
    ├── SM_PG_DoorFrame.fbx
    ├── SM_PG_WindowFrame.fbx
    ├── SM_PG_WindowBars.fbx
    ├── SM_PG_Stair_Stone.fbx
    ├── SM_PG_Stair_Wood.fbx
    ├── SM_PG_Pillar_Stone.fbx
    ├── SM_PG_Pillar_Wood.fbx
    ├── SM_PG_Fence_Wood.fbx
    ├── SM_PG_Fence_Stone.fbx
    ├── SM_PG_ShopFront.fbx
    ├── SM_PG_Gate.fbx
    └── (LOD variants included in each FBX)
```
