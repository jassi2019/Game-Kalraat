# KAALRAAT — Phase 3B: Purana Gaon Village Assembly Report

**Date:** 2026-08-15
**Status:** COMPLETE
**Blender Version:** 5.2.0 LTS
**Output:** `Assets/Blender/PuranaGaon/PG_PuranaGaon_Map.blend`

---

## Scene Statistics

| Metric | Count |
|---|---|
| Total objects | 233 |
| Buildings | 12 |
| Building pieces (meshes) | 149 |
| Loot markers | 40 |
| Traversal routes | 5 |
| Road segments | 6 |
| Unique meshes | 33 |
| Materials | 7 |

---

## 12 Buildings

| # | Building ID | Type | Location (cm) | Rot | Pieces | Modular Assets Used |
|---|---|---|---|---|---|---|
| 1 | PG_House_S_1 | House Small | (-2500, -2000, 0) | 15° | 11 | Wall, Wall_Half, Wall_Door, Wall_Window, Floor_Stone, Roof_Tile, DoorFrame, WallCorner |
| 2 | PG_House_S_2 | House Small | (1500, -1000, 0) | -20° | 8 | Wall, Wall_Half, Wall_Door, Wall_Window, Floor_Stone, Roof_Thatch, DoorFrame |
| 3 | PG_House_S_3 | House Small | (-2000, 2000, 0) | 45° | 7 | Wall, Wall_Door, Floor_Stone, Roof_Thatch, DoorFrame |
| 4 | PG_House_S_4 | House Small (damaged) | (-1500, 3500, 0) | -10° | 9 | Wall_Half, Wall_Door, Wall_Window, WallBroken, Floor_Stone, Roof_Tile, DoorFrame, Door_Broken |
| 5 | PG_House_M_1 | House Medium | (-2000, -500, 0) | 5° | 19 | Wall, Wall_Half, Wall_Door, Wall_Window, Wall_Door (interior), Floor_Stone x2, Roof_Tile x2, DoorFrame x3, Door, Pillar_Stone x2 |
| 6 | PG_House_M_2 | House Medium | (1000, 2500, 0) | -30° | 15 | Wall, Wall_Half, Wall_Door, Wall_Window, Wall_Door (interior), Floor_Stone, Floor_Wood, Roof_Thatch x2, DoorFrame, Door |
| 7 | PG_House_2S_1 | Two-Story | (1500, 1000, 0) | 0° | 30 | Wall, Wall_Half, Wall_Door, Wall_Window (x6), Floor_Stone, Floor_Wood, Roof_Flat x2, Stair_Stone, DoorFrame x2, Door x2, Pillar_Stone x4, Balcony |
| 8 | PG_Shop_1 | Shop | (1000, -2500, 0) | -5° | 8 | ShopFront, Wall, Floor_Stone, Roof_Flat, Pillar_Wood x2 |
| 9 | PG_Shop_2 | Shop | (-2500, 1500, 0) | 25° | 9 | ShopFront, Wall, Wall_Half x2, Wall_Window, Floor_Stone, Roof_Tile, Pillar_Wood x2 |
| 10 | PG_Well | Compound | (0, 0, 0) | 0° | 7 | Fence_Stone x4, Pillar_Wood x2, Fence_Wood (beam) |
| 11 | PG_Ruin_1 | Ruin | (1500, 3500, 0) | 60° | 7 | WallBroken x2, Wall_Half, WallBroken, Floor_Stone, Fence_Wood (debris), Door_Broken (debris) |
| 12 | PG_Compound | Compound | (0, 3000, 0) | 0° | 7 | Fence_Stone x6, Gate |

### Building Variety

- 4 small houses (each different wall/roof/door combinations)
- 2 medium houses (different interior layouts, roof types)
- 1 two-story house (rooftop access, balcony, internal stairs)
- 2 shops (different fronts, one flat roof, one tiled)
- 1 well (courtyard centerpiece)
- 1 ruin (broken walls, no roof, debris)
- 1 compound (boundary walls with gate)

**No two buildings are identical.**

---

## 40 Loot Marker Locations

| Range | Location Type | Count | Building Association |
|---|---|---|---|
| PG_Loot_001 – PG_Loot_002 | Interior floor | 2 | PG_House_S_1 |
| PG_Loot_003 – PG_Loot_004 | Interior floor | 2 | PG_House_S_2 |
| PG_Loot_005 – PG_Loot_006 | Interior floor | 2 | PG_House_S_3 |
| PG_Loot_007 – PG_Loot_009 | Interior floor | 3 | PG_House_S_4 |
| PG_Loot_010 – PG_Loot_013 | Interior floor | 4 | PG_House_M_1 |
| PG_Loot_014 – PG_Loot_017 | Interior floor | 4 | PG_House_M_2 |
| PG_Loot_018 – PG_Loot_020 | Interior ground floor | 3 | PG_House_2S_1 |
| PG_Loot_021 – PG_Loot_022 | Interior upper floor | 2 | PG_House_2S_1 (Z=310) |
| PG_Loot_023 – PG_Loot_025 | Interior + counter | 3 | PG_Shop_1 (one at Z=95 surface) |
| PG_Loot_026 – PG_Loot_028 | Interior + counter | 3 | PG_Shop_2 (one at Z=95 surface) |
| PG_Loot_029 | Outdoor | 1 | PG_Well area |
| PG_Loot_030 – PG_Loot_031 | Interior | 2 | PG_Ruin_1 |
| PG_Loot_032 | Outdoor ground | 1 | Near well |
| PG_Loot_033 | Outdoor ground | 1 | Road junction north |
| PG_Loot_034 | Outdoor ground | 1 | Behind compound wall |
| PG_Loot_035 | Outdoor surface | 1 | Shop 1 counter exterior (Z=95) |
| PG_Loot_036 | Outdoor surface | 1 | Shop 2 table exterior (Z=75) |
| PG_Loot_037 | Outdoor ground | 1 | Near cart (road edge NW) |
| PG_Loot_038 | Outdoor ground | 1 | Road edge east |
| PG_Loot_039 | Outdoor ground | 1 | Between houses M1 and S1 |
| PG_Loot_040 | Outdoor ground | 1 | South road exit |

**31 interior + 9 outdoor = 40 total**

---

## 5 Traversal Routes

| Route | Name | Waypoints | Description |
|---|---|---|---|
| 1 | PG_Route_01_MainLane_NS | 7 | North entry → village center → south exit. Primary N-S axis. |
| 2 | PG_Route_02_EastLane | 7 | Eastern loop around House_2S_1 and shops. |
| 3 | PG_Route_03_WestLane | 7 | Western path through houses and past compound wall. |
| 4 | PG_Route_04_RooftopRoute | 4 | House_2S_1 rooftop → first floor → shop roof (elevated). |
| 5 | PG_Route_05_CourtyardHub | 7 | Central well area hub connecting all lanes (star pattern). |

---

## Road Layout

| Road | Type | Points | Description |
|---|---|---|---|
| PG_Road_Main_NS | Main Road | 7 | N-S through village center, connects to Mandir Hill (N) and Escape Ghat (S) |
| PG_Road_East_Branch | Secondary | 4 | East branch to future east POIs |
| PG_Road_West_Branch | Secondary | 4 | West branch through village outskirts |
| PG_Road_South_Exit | Secondary | 3 | South exit toward Escape Ghat |
| PG_Path_Courtyard_E | Footpath | 4 | Courtyard to east side |
| PG_Path_Courtyard_W | Footpath | 4 | Courtyard to west side |

---

## Scene Organization

```
PG_PuranaGaon (Collection)
├── Buildings (149 objects)
│   ├── PG_House_S_1 (Empty root + 11 mesh children)
│   ├── PG_House_S_2 (Empty root + 8 mesh children)
│   ├── PG_House_S_3 (Empty root + 7 mesh children)
│   ├── PG_House_S_4 (Empty root + 9 mesh children)
│   ├── PG_House_M_1 (Empty root + 19 mesh children)
│   ├── PG_House_M_2 (Empty root + 15 mesh children)
│   ├── PG_House_2S_1 (Empty root + 30 mesh children)
│   ├── PG_Shop_1 (Empty root + 8 mesh children)
│   ├── PG_Shop_2 (Empty root + 9 mesh children)
│   ├── PG_Well (Empty root + 7 mesh children)
│   ├── PG_Ruin_1 (Empty root + 7 mesh children)
│   └── PG_Compound (Empty root + 7 mesh children)
├── Roads (6 curve objects)
├── Props (empty — for future prop placement)
├── LootMarkers (40 empty sphere markers)
├── TraversalRoutes (5 curve objects)
└── Blockout (1 ground plane)
```

---

## Performance Notes

- **Mesh instancing:** All building pieces reference the same 33 unique mesh data blocks. Blender uses linked duplicates — identical mesh data is shared, not copied.
- **Material sharing:** All 7 materials are shared across all objects. No per-object material duplication.
- **Total tri count estimate:** ~8,000–12,000 tris for the entire village (LOD0) — well within mobile budget.
- **Building hierarchy:** Each building is parented to an Empty root. Moving/rotating the root moves the entire building. This matches UE's actor/component pattern.
- **Loot markers:** Zero geometry — empty objects only. No render cost.
- **Route curves:** Thin bevel depth for visualization only. Can be hidden in UE export.

---

## Verified Checklist

| Check | Result |
|---|---|
| 12 buildings assembled | PASS |
| 40 loot markers placed | PASS |
| 5 traversal routes created | PASS |
| All buildings use existing modular kit | PASS |
| No two buildings identical | PASS |
| .blend file exists and valid | PASS |
| Assembly script exists | PASS |
| Modular kit .blend exists | PASS |
| No Phase 1/2 systems modified | PASS |
| Collections properly organized | PASS |
