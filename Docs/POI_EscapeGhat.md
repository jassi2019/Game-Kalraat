# POI Layout: Escape Ghat

**POI ID:** EscapeGhat
**Type:** Coastal
**Loot Tier:** Medium (Objective area)
**Horror Intensity:** 0.6
**Radius:** 6000cm (60m)

---

## Overview

River/coastal ghat with stone steps descending to the water. Future escape objective location. Boat-accessible shoreline with a wooden dock. Designed as a chokepoint — players must expose themselves on the open ghat steps to reach the water.

## Elevation Profile

```
    Road Level (0cm)
        |
    Ghat Upper Platform (-100cm)
        |
    Steps (-100 to -300cm)
        |
    Lower Platform (-300cm)
        |
    Water Level (-400cm approx)
    ─────── River/Coast ───────
```

## Layout Plan (Top-Down)

```
                    N
                    |
              [Path from Purana Gaon]
                    |
    ┌───────────────┼───────────────┐
    │  Canopy_1     │               │
    │               │   Pillar Row  │
    │  ── Upper Platform ──         │
    │     ↓    ↓    ↓    ↓          │
    │  ── Wide Ghat Steps ──        │
    │     ↓    ↓    ↓    ↓          │
    │  ── Lower Platform ──         │
    │         |              Dock   │
    │     Boat_1    Boat_Broken     │
    └─────────── WATER ─────────────┘
                ↓ ↓ ↓
              River/Coast
```

## Structure Placements (7 structures)

| # | Building ID | Type | Relative Offset (cm) | Elevation | Rotation | Loot Spawns | Notes |
|---|---|---|---|---|---|---|---|
| 1 | EG_Steps_Wide_1 | GhatStructure | (0, 0, -100) | Slope | 0° | 0 | Main ghat steps left |
| 2 | EG_Steps_Wide_2 | GhatStructure | (600, 0, -100) | Slope | 0° | 0 | Main ghat steps right |
| 3 | EG_Platform_Upper | GhatStructure | (300, -1500, -50) | Upper | 0° | 2 | Upper landing |
| 4 | EG_Platform_Lower | GhatStructure | (300, 1500, -300) | Lower | 0° | 1 | Lower at water |
| 5 | EG_Canopy | GhatStructure | (-1000, -1000, 0) | Road level | 15° | 3 | Covered area |
| 6 | EG_Dock | GhatStructure | (2000, 1500, -350) | Water level | -10° | 1 | Wooden boat dock |
| 7 | EG_Wall | GhatStructure | (-500, 500, -50) | Mid | 0° | 0 | Retaining wall |

**Total Loot Spawns in Structures: 7**

## Loot Spawn Locations (12 total)

- 7 inside structures (as above)
- 2 near boats (Boat_Small, Boat_Broken)
- 1 on dock (crates area)
- 1 at road junction (where path meets ghat)
- 1 behind canopy (hidden)

## Approach Routes (4)

1. **Main Path (N):** From Purana Gaon direction. Open road.
2. **Coastal East:** Along the river/coastline from the east. Low ground.
3. **West Hill Descent:** Down from higher terrain on the west side.
4. **Water Approach:** Swimming from across the river. Slowest but least expected.

## Cover Positions

- Ghat pillars (along the steps)
- Canopy structure (main cover)
- Boats (beached and broken)
- Retaining wall
- Fish crates at dock
- Lower platform edge (partial cover from above)

## Water Interaction

- Steps descend into swimmable water
- Dock extends into boat-depth water
- Shore collision allows walking in/out
- Boat_Small = future vehicle (Phase 4+)
- Shallow areas near steps, deeper at dock

## Future Escape Objective Preparation

- Lower platform = future escape interaction zone
- Dock = future boat departure point
- Canopy = future timer/objective UI trigger area
- The ghat is intentionally exposed — defending the escape point is hard
- Multiple approach routes mean the escape team must watch all angles
