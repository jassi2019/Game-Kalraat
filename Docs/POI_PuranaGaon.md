# POI Layout: Purana Gaon (Old Village)

**POI ID:** PuranaGaon
**Type:** Village
**Loot Tier:** High
**Horror Intensity:** 0.6
**Radius:** 8000cm (80m)

---

## Overview

Dense abandoned village with narrow lanes, varied buildings, and multiple levels. Designed for CQB with strong rotation options. The village is NOT a grid — buildings have organic placement with varied angles, elevations, and gaps.

## Layout Plan (Top-Down)

```
                    N
                    |
        [Road In] --|-- [Road Out to Mandir Hill]
                    |
    ┌───────────────┼───────────────┐
    │  House_S_1    │   Shop_1      │
    │    ↕ lane     │     ↕ lane    │
    │  House_M_1 ←──┤──→ House_S_2  │
    │               │               │
    │     ┌─ Courtyard (Well) ─┐    │
    │     │                    │    │
    │  Shop_2     House_2S_1   │    │
    │     ↕ lane               │    │
    │  House_S_3   House_M_2   │    │
    │               ↕          │    │
    │  ── Compound Wall ───    │    │
    │               │          │    │
    │  House_S_4   Ruin_1      │    │
    └───────────────┼───────────────┘
                    |
              [Path to Escape Ghat]
```

## Building Placements (12 structures)

| # | Building ID | Type | Relative Offset (cm) | Rotation | Loot Spawns | Rooftop | Entries |
|---|---|---|---|---|---|---|---|
| 1 | PG_House_S_1 | House_Small | (-2500, -2000, 0) | 15° | 2 | NO | 2 |
| 2 | PG_House_S_2 | House_Small | (1500, -1000, 0) | -20° | 2 | NO | 2 |
| 3 | PG_House_S_3 | House_Small | (-2000, 2000, 0) | 45° | 2 | NO | 1 |
| 4 | PG_House_S_4 | House_Small | (-1500, 3500, 0) | -10° | 3 | NO | 2 |
| 5 | PG_House_M_1 | House_Medium | (-2000, -500, 0) | 5° | 4 | NO | 3 |
| 6 | PG_House_M_2 | House_Medium | (1000, 2500, 0) | -30° | 4 | NO | 2 |
| 7 | PG_House_2S_1 | House_TwoStory | (1500, 1000, 0) | 0° | 5 | YES | 3 |
| 8 | PG_Shop_1 | Shop | (1000, -2500, 0) | -5° | 3 | NO | 1 |
| 9 | PG_Shop_2 | Shop | (-2500, 1500, 0) | 25° | 3 | NO | 1 |
| 10 | PG_Well | Compound | (0, 0, 0) | 0° | 1 | NO | 4 |
| 11 | PG_Ruin_1 | Ruin | (1500, 3500, 0) | 60° | 2 | NO | 3 |
| 12 | PG_Compound | Compound | (0, 3000, 0) | 0° | 0 | NO | 2 |

**Total Loot Spawns in Buildings: 31**

## Loot Spawn Locations (40 total)

- 31 inside buildings (as above)
- 3 outdoor ground spawns (near well, at road junction, behind compound wall)
- 3 surface spawns (on shop counters, tables)
- 3 vehicle-area spawns (near cart, at road edge)

## Traversal Routes

1. **Main Lane (N-S):** Road entry → through village center → exit south
2. **East Lane:** Loops around House_2S_1 and shops
3. **West Lane:** Through houses, past compound wall
4. **Rooftop Route:** House_2S_1 roof → jump to Shop_1 roof (future)
5. **Courtyard Hub:** Central well area connects all lanes

## Cover Positions

- Compound walls throughout
- Building corners at every intersection
- Cart and barrels at road junctions
- Sandbag positions at village entries
- Window positions in every building

## Future Horror Preparation

- Well = future Chhaya emergence point
- Ruin_1 = future horror trigger zone
- House_2S_1 upper floor = future audio scare location
- Central courtyard = future ritual event area
