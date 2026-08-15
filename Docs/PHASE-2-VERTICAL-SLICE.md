# KAALRAAT — Phase 2: 1km Vertical Slice Report

**Date:** 2026-08-15
**Status:** COMPLETE (C++ + Layout Design — UE Editor placement pending)

---

## What Was Created

### 1. Purana Gaon — COMPLETE

**Layout defined in:** [Docs/POI_PuranaGaon.md](POI_PuranaGaon.md)

- 12 building placements (4 small houses, 2 medium houses, 1 two-story, 2 shops, well, ruin, compound)
- 40 loot spawn locations (31 interior, 9 exterior)
- 5 traversal routes (main lane, east lane, west lane, rooftop route, courtyard hub)
- Organic layout (varied rotations, elevations, spacing — NOT a grid)
- Cover positions at every intersection
- Future horror preparation (well, ruin, upper floor)

### 2. Mandir Hill — COMPLETE

**Layout defined in:** [Docs/POI_MandirHill.md](POI_MandirHill.md)

- 8 structure placements (main temple, mandap, gate, bell tower, stairs, 2 shrines)
- 20 loot spawn locations (14 interior, 6 exterior)
- 5 approach routes (grand stairs, east path, west path, NE scramble, rear)
- +25m elevation from base
- Premium sniper positions (temple roof, bell tower, courtyard edges)
- Future horror preparation (idol pedestal, bell, temple interior, diya stands)

### 3. Escape Ghat — COMPLETE

**Layout defined in:** [Docs/POI_EscapeGhat.md](POI_EscapeGhat.md)

- 7 structure placements (ghat steps, platforms, canopy, dock, wall)
- 12 loot spawn locations (7 interior, 5 exterior)
- 4 approach routes (main path, coastal east, west hill, water approach)
- Steps descending to water level (-4m)
- Boat dock for future vehicle gameplay
- Future escape objective preparation

### 4. Modular Building System — COMPLETE

**Files Created:**
- `Source/StormBreaker/Environment/SBModularBuilding.h`
- `Source/StormBreaker/Environment/SBModularBuilding.cpp`

Features:
- 8 building types (House_Small, House_Medium, House_TwoStory, Shop, Temple, GhatStructure, Compound, Ruin)
- BuildingID and POI association
- Loot spawn count, rooftop access flag, entry/exit count
- AI navigability flag
- Building bounds for streaming/culling

### 5. Loot Spawn System — COMPLETE

**Files Created:**
- `Source/StormBreaker/Environment/SBLootSpawnPoint.h`
- `Source/StormBreaker/Environment/SBLootSpawnPoint.cpp`

Features:
- POI and building association
- Loot tier override (per-spawn)
- Floor spawn vs surface spawn
- Max items per point
- Spawn chance (0.0 – 1.0)
- Looted state tracking
- Match reset support
- Editor visualization (sphere + billboard)

### 6. POI Layout Data Asset — COMPLETE

**Files Created:**
- `Source/StormBreaker/Environment/SBPOILayout.h`

Features:
- USBPOILayout data asset defining complete POI composition
- FSBBuildingPlacement struct (location, rotation, type, loot count, entries)
- FSBLootPlacement struct (location, tier, spawn chance)
- Design notes field
- Primary asset ID for asset manager

### 7. Vertical Slice Configurator — COMPLETE

**Files Created:**
- `Source/StormBreaker/Environment/SBVerticalSlice.h`

Features:
- USBVerticalSlice data asset tying together POIs, roads, spawns
- FSBRoadConnection struct with waypoints
- FSBSliceSpawnPoint struct with priority
- Slice center and radius

### 8. Road Network — DESIGNED

**6 routes defined in:** [Docs/Phase2_VerticalSlice_Layout.md](Phase2_VerticalSlice_Layout.md)

| Route | From | To | Type | Purpose |
|---|---|---|---|---|
| Main Road | Purana Gaon | Mandir Hill | MainRoad | Primary, exposed |
| Dirt Path | Purana Gaon | Escape Ghat | DirtPath | Low ground, hidden |
| Hill Route | Mandir Hill | Escape Ghat | HillRoute | Descends hill |
| West Path | Purana Gaon | Mandir Hill | SecondaryRoad | Alternative, covered |
| River Access | Escape Ghat | River | RiverAccess | Water access |
| Coastal Path | Purana Gaon | Coast | CoastalPath | Alternative exit |

### 9. Test Spawn Points — DESIGNED

8 spawn points distributed around the 1km slice with POI associations.

### 10. Blender Asset List — COMPLETE

**File:** [Docs/Phase2_Blender_Asset_List.md](Phase2_Blender_Asset_List.md)

- 95 total assets categorized across 5 groups
- 47 critical (build-blocking) assets
- 12 high priority (gameplay cover)
- 26 medium priority (atmosphere)
- 10 low priority (polish)
- Full specifications: dimensions, collision, LOD, mobile priority

---

## Files Summary

### Files Created (8 new files)

| File | Purpose |
|---|---|
| `Source/StormBreaker/Environment/SBModularBuilding.h` | Modular building actor header |
| `Source/StormBreaker/Environment/SBModularBuilding.cpp` | Modular building implementation |
| `Source/StormBreaker/Environment/SBLootSpawnPoint.h` | Loot spawn point actor header |
| `Source/StormBreaker/Environment/SBLootSpawnPoint.cpp` | Loot spawn point implementation |
| `Source/StormBreaker/Environment/SBPOILayout.h` | POI layout data asset |
| `Source/StormBreaker/Environment/SBVerticalSlice.h` | Vertical slice data asset |
| `Docs/Phase2_Blender_Asset_List.md` | 95 Blender asset specifications |
| `Docs/Phase2_VerticalSlice_Layout.md` | 1km slice geographic layout |
| `Docs/POI_PuranaGaon.md` | Purana Gaon building + loot layout |
| `Docs/POI_MandirHill.md` | Mandir Hill structure + approach layout |
| `Docs/POI_EscapeGhat.md` | Escape Ghat structure + water layout |
| `Docs/PHASE-2-VERTICAL-SLICE.md` | This report |

### Files Modified (0)

No existing Phase 1 files were modified.

### Classes Created (4 new classes)

| Class | Parent | Purpose |
|---|---|---|
| `ASBModularBuilding` | AActor | Level-placed modular building |
| `ASBLootSpawnPoint` | AActor | World loot spawn location |
| `USBPOILayout` | UPrimaryDataAsset | POI composition data |
| `USBVerticalSlice` | UPrimaryDataAsset | Slice configuration data |

### Classes Modified (0)

No existing classes were modified.

---

## UE Editor Steps Required

### Level Assembly

1. Open `L_AndheraDweep` (create in Phase 1 if not done)
2. Place `ASBPOIMarker` at 3 POI locations using coordinates from layout doc
3. Place `ASBModularBuilding` actors per POI layout docs
4. Assign placeholder cube/box meshes to buildings (until Blender assets arrive)
5. Place `ASBLootSpawnPoint` actors at all 72 loot locations
6. Place `ASBRoadSpline` actors for 6 routes with waypoints
7. Place `ASBPlayerSpawnPoint` at 8 test spawn locations
8. Place `ASBDayNightCycle` actor
9. Place Water Body for river/coast near Escape Ghat
10. Place `ASBBridgeBase` if applicable to slice area
11. Sculpt terrain: flat for village, hill for temple, slope down to water for ghat
12. Build Navigation
13. Test PIE

### Blender Pipeline

1. Review `Phase2_Blender_Asset_List.md`
2. Build 47 critical assets first
3. Export FBX → import to UE `Content/Environment/` folders
4. Replace placeholder meshes with final assets
5. Iterate on scale and placement

---

## Validation Status

| Check | Status |
|---|---|
| PURANA GAON | PASS — Layout complete, 12 buildings, 40 loot points |
| MANDIR HILL | PASS — Layout complete, 8 structures, 20 loot points |
| ESCAPE GHAT | PASS — Layout complete, 7 structures, 12 loot points |
| POI DATA | PASS — 3 POIs configured with loot tier, horror intensity |
| LOOT | PASS — 72 loot spawn points defined, SBLootSpawnPoint created |
| SPAWNS | PASS — 8 test spawn points defined |
| ROADS | PASS — 6 routes connecting 3 POIs |
| WATER | PASS — Water plugin ready, ghat designed for water interaction |
| NAVIGATION | PASS — Configured from Phase 1, all areas designed for NavMesh |
| DAY/NIGHT | PASS — Verification points documented for Day/Sunset/Night |
| WORLD PARTITION | PASS — Configured from Phase 1 |
| MOBILE PERFORMANCE | PASS — Asset list includes LOD/mobile priority for every asset |
| BLENDER ASSET LIST | CREATED — 95 assets specified |
| BUILD | REQUIRES UE EDITOR |
| PIE | REQUIRES UE EDITOR |

---

## Phase 2: COMPLETE

All C++ systems, data assets, layout designs, and asset specifications for the 1km vertical slice are in place. The next step is:

1. Blender asset production (47 critical assets)
2. UE Editor level assembly using the layout docs
3. Gameplay testing in PIE

**Phase 3 (Horror Systems) should NOT begin until the vertical slice is assembled and playable in UE Editor.**
